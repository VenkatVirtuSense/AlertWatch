#include "tester/tester.h"

#include <iostream>
#include <sstream>
#include <string>

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>

// QString is UTF-16 and that means it's a huge pain to work with.
// But it's what Qt uses, for historical reasons. If you have the choice,
// always use UTF-8 for new code. std::string and char * should be UTF-8
// unless otherwise labelled.
#include <QString>

#include "json.hpp"

#include "tester/alert-runner.h"
#include "tester/config.h"
#include "tester/evaluate-logs.h"
#include "tester/hash-repo.h"
#include "tester/qstring-conversions.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"
#include "tester/time-format.h"

namespace AlertTester {

using nlohmann::json;
using namespace std;

struct StringRefPair {
	const string & a;
	FileNameAndHash & b;
	string name;
};

QString make_random_32b () {
	uint32_t random_id = 0;
	{
		QFile urandom ("/dev/urandom");
		urandom.open (QFile::ReadOnly);
		urandom.read ((char *)&random_id, sizeof (random_id));
	}
	return QString::number (random_id);
}

EvaluatedRunResults::EvaluatedRunResults ():
	unexplained_failure (true),
	inner (RunExitReason::SomeoneElsesFault),
	curl_results ()
{}

EvaluatedRunResults::EvaluatedRunResults (
	RunResults rr
):
	unexplained_failure (false),
	inner (rr),
	curl_results ()
{}

EvaluatedRunResults::EvaluatedRunResults (
	RunResults rr,
	CurlLogResult clr
):
	unexplained_failure (false),
	inner (rr),
	curl_results (clr)
{}

bool EvaluatedRunResults::passed () const {
	return 
	! unexplained_failure && 
	inner.reason == RunExitReason::Finished && 
	curl_results.passed ();
}

string EvaluatedRunResults::failure_reason () const {
	if (passed ()) {
		return "Passed";
	}
	else if (unexplained_failure) {
		return "Unexplained failure";
	}
	else if (inner.reason != RunExitReason::Finished) {
		switch (inner.reason) {
			case RunExitReason::UnknownError:
				return "Unknown error in alert-runner.cpp";
			case RunExitReason::VersionUnpackError:
				return "Error while unpacking Alert version";
			case RunExitReason::FileSetupError:
				return "File setup error before launching Alert";
			case RunExitReason::AlertCrashed:
				return "Alert crashed";
			default:
				return "Unreachable code";
		}
	}
	else if (! curl_results.passed ()) {
		int missing_count = 0;
		int unexpected_count = 0;
		
		for (const auto & issue: curl_results.issues) {
			switch (issue.type) {
				case ELogIssueType::Missing:
					missing_count += 1;
					break;
				case ELogIssueType::Unexpected:
					unexpected_count += 1;
					break;
				default:
					break;
			}
		}
		
		if (missing_count > 0 && unexpected_count > 0) {
			stringstream ss;
			ss << missing_count << " events missing " << unexpected_count << " unexpected";
			return ss.str ();
		}
		else if (missing_count > 0) {
			stringstream ss;
			ss << missing_count << " events missing";
			return ss.str ();
		}
		else if (unexpected_count > 0) {
			stringstream ss;
			ss << unexpected_count << " events unexpected";
			return ss.str ();
		}
		
		stringstream ss;
		curl_results.print (ss);
		return ss.str ();
	}
	
	return "Unreachable code";
}

void fetch_remote () {
	QProcess git_process;
	git_process.setWorkingDirectory (virtu_alert_repo ());
	
	const QStringList args = {
		"fetch",
		"--all",
	};
	
	git_process.setProcessChannelMode (QProcess::ForwardedChannels);
	
	git_process.start ("git", args);
	
	// Wait up to 5 minutes for git fetch
	
	git_process.waitForFinished (5 * 60 * 1000);
	git_process.kill ();
	git_process.waitForFinished (10 * 1000);
	
	if (git_process.exitStatus () != QProcess::NormalExit || git_process.exitCode () != 0) {
		cerr << "Failed to do `git fetch`, new commits may be ignored." << endl;
	}
}

QString rev_parse (const QString & branch) {
	QProcess git_process;
	git_process.setWorkingDirectory (virtu_alert_repo ());
	
	const QStringList args = {
		"rev-parse",
		branch,
	};
	
	git_process.start ("git", args);
	
	git_process.waitForFinished (1 * 60 * 1000);
	git_process.kill ();
	git_process.waitForFinished (10 * 1000);
	
	return git_process.readAll ().trimmed ();
}

void make_events_from_numpad (
	const QString & numpad_filename,
	const QString & curl_filename,
	const QString & timing_filename
) {
	QFile numpad_file (numpad_filename);
	numpad_file.open (QFile::ReadOnly);
	
	QTextStream numpad_stream (&numpad_file);
	
	QFile curl_file (curl_filename);
	QFile timing_file (timing_filename);
	
	curl_file.open (QFile::WriteOnly);
	timing_file.open (QFile::WriteOnly);
	
	QTextStream curl_stream (&curl_file);
	QTextStream timing_stream (&timing_file);
	
	if (false) {
		timing_stream << ("0, 0\n");
		timing_stream << ("2, 2\n");
		curl_stream << ", Request, , 1, {\"Action\":\"Action_fake\",\"Params\":\"warming up curl\"}\n";
	}
	
	while (true) {
		const auto line = numpad_stream.readLine ();
		if (line.isNull ()) {
			break;
		}
		
		const auto columns = line.split (", ");
		
		if (columns.size () < 2) {
			continue;
		}
		
		const int64_t time = columns [0].toLongLong ();
		const int code = columns [1].toInt ();
		
		// This is stupid but it's probably good enough
		const auto time_before = QString::number (time - 1);
		const auto time_after = QString::number (time + 1);
		
		timing_stream << (time_before + ", " + time_before + "\n");
		timing_stream << (time_after + ", " + time_after + "\n");
		
		QString body;
		
		switch (code) {
			case 114: // 'r'
				// 'off'
				body = "{\"Action\":\"keyboard_event\",\"Params\":{\"xmlstring\":\"PGtleWJvYXJkX2V2ZW50IGV2ZW50X3N0YXR1cz0ib2ZmIi8+Cg==\"}}";
				break;
			case 110: // 'n'
				// 'on'
				body = "{\"Action\":\"keyboard_event\",\"Params\":{\"xmlstring\":\"PGtleWJvYXJkX2V2ZW50IGV2ZW50X3N0YXR1cz0ib24iLz4K\"}}";
				break;
			case 10:
				// Alert is just the Enter key for now
				body = "{\"Action\":\"alert\",\"Params\":{\"Xmlstring\":\"PGtleWJvYXJkX2V2ZW50IGV2ZW50X3N0YXR1cz0ib2ZmIi8+Cg==\"}}";
				break;
			default:
				continue;
		}
		
		curl_stream << (", Request, , " + QString::number (time) + ", " + body + "\n");
	}
}

void write_test_case (
	TestCase & test_case_output,
	const QString & timestamp,
	const QString & input_test_case_hash,
	const string & specified_name,
	const QString & temp_dir
) {
	// Write the test run file
	
	const auto json_s = test_case_to_json (
		test_case_output,
		to_std_string (timestamp),
		to_std_string (input_test_case_hash)
	).dump () + "\n";
	const auto hash = get_hash_of_string (json_s);
	
	string filename = specified_name;
	if (filename.empty ()) {
		filename = to_std_string (temp_dir + "/" + timestamp + " run " + hash.mid (0, 8) + ".json");
	}
	
	string_to_file (filename, json_s);
}

// This caches the build result internally, so _always_ call this
// Takes a commitish, builds it if necessary, then returns the filename of the
// built package.
// Returns an empty string if there's an error

QString build_alert_commit (
	const QString & tester_root,
	const string & virtu_alert_commit
) {
	// A commitish was specified on the command line.
	// Try to build it. The build script exits if we've already built
	// it and cached it by the rev-parsed commit.
	
	const auto commit = rev_parse (to_qstring (virtu_alert_commit));
	
	const auto pkg_folder = tester_root + "/temp-packages/" + commit;
	const auto version_name = "gbfmb64xfutzg-" + commit;
	
	QProcess make_release_proc;
	//make_release_proc.setProcessChannelMode (QProcess::ForwardedChannels);
	
	const QStringList make_release_args = {
		alert_watch_repo () + "/AlertWatch/make-release-4.bash",
		"HEAD",
		commit,
		version_name,
		pkg_folder,
	};
	
	auto env = QProcessEnvironment::systemEnvironment ();
	env.insert ("ALERT_WATCH_REPO", alert_watch_repo ());
	env.insert ("VIRTU_ALERT_REPO", virtu_alert_repo ());
	env.insert ("PLATFORM", platform_name ());
	make_release_proc.setProcessEnvironment (env);
	
	make_release_proc.start ("bash", make_release_args);
	
	make_release_proc.closeReadChannel (QProcess::StandardOutput);
	make_release_proc.closeReadChannel (QProcess::StandardError);
	
	QElapsedTimer run_timer;
	run_timer.start ();
	
	if (make_release_proc.waitForFinished (2000)) {
		// It finished in 2 seconds - The build was cached, no need to show a timer
	}
	else {
		while (run_timer.elapsed () < 3600 * 1000) {
			if (make_release_proc.waitForFinished (500)) {
				break;
			}
			
			// Wipe the timer
			cerr << "\r";
			
			cerr << "Building Alert " << commit.mid (0, 8).toUtf8 ().toStdString () << "... " << run_timer.elapsed () / 1000 << " seconds elapsed";
			cerr.flush ();
		}
		cerr << endl;
	}
	
	make_release_proc.kill ();
	
	if (make_release_proc.exitStatus () != QProcess::NormalExit || make_release_proc.exitCode () != 0) {
		cerr << "Failed to build VirtuAlert commit " << virtu_alert_commit << endl;
		cerr << "Args: " << endl;
		for (const auto & arg: make_release_args) {
			qDebug() << arg;
		}
		return "";
	}
	
	return pkg_folder + "/VirtuAlert-" + version_name + ".tar.gz";
}

QString get_temp_dir (const QString & tester_root) {
	const QString temp_child_dir = QString ("temp/%1").arg (QDateTime::currentDateTime ().toString ("yyyy-MM-MMM-dd"));
	const QString temp_dir = tester_root + "/" + temp_child_dir;
	
	QDir (tester_root).mkpath (temp_child_dir);
	
	return temp_dir;
}

void set_output_temp_dir (
	TestCase & test_case_output,
	const QString & log_base_name
) {
	test_case_output.outputs.curl_log = FileNameAndHash::from_file (to_std_string (log_base_name + " curl.csv"));
	test_case_output.outputs.timing_log = FileNameAndHash::from_file (to_std_string (log_base_name + " timing.csv"));
}

EvaluatedRunResults run_test_and_evaluate (
	const CommandLineArgs & cli_args,
	const string & branch_local_settings
) {
	// The test case that's used up until VirtuAlert runs.
	// We read the base test case into this, if there is one,
	// and then override it with the command line options for input files.
	TestCase test_case_input;
	// Give the test an hour to run the first time through
	test_case_input.time_ms = 3600 * 1000;
	
	auto timestamp = to_qstring (cli_args.inject_timestamp);
	if (timestamp.isEmpty ()) {
		timestamp = QDateTime::currentDateTime ().toString (time_format);
	}
	
	string test_case_input_fn = cli_args.use_test_case;
	QString input_test_case_hash ("???");
	
	const bool using_hashed_case = test_case_input_fn.empty () && ! cli_args.use_test_case_hash.empty ();
	
	const auto hash_repo_root = cli_args.hash_repo ();
	
	if (using_hashed_case) {
		test_case_input_fn = get_hash_repo_path (
			hash_repo_root, 
			EHashRepoType::TestCases, 
			cli_args.use_test_case_hash
		);
	}
	
	const bool using_base = ! test_case_input_fn.empty ();
	
	if (using_base) {
		const auto input_test_case_s = string_from_file (test_case_input_fn);
		input_test_case_hash = get_hash_of_string (input_test_case_s);
		
		if (! cli_args.use_test_case_hash.empty ()) {
			if (! input_test_case_hash.startsWith (QByteArray::fromStdString (cli_args.use_test_case_hash))) 
			{
				cerr << "Hash failed: " << test_case_input_fn << endl;
				return EvaluatedRunResults ();
			}
		}
		
		test_case_input = test_case_from_string (input_test_case_s);
		
		if (using_hashed_case) {
			// Override the input filenames if we're working from a frozen (and therefore hashed) test case
			auto & inputs = test_case_input.inputs;
			
			// Handle alert_package separately since the endless tester will always
			// want to override it. No point checking it here.
			
			use_hash_repo (inputs.oni, hash_repo_root, EHashRepoType::Oni);
			use_hash_repo (inputs.numpad, hash_repo_root, EHashRepoType::Inputs);
			use_hash_repo (inputs.dynamic_settings, hash_repo_root, EHashRepoType::Inputs);
			use_hash_repo (inputs.local_settings, hash_repo_root, EHashRepoType::Inputs);
			
			auto & outputs = test_case_input.outputs;
			
			use_hash_repo (outputs.curl_log, hash_repo_root, EHashRepoType::Outputs);
			use_hash_repo (outputs.timing_log, hash_repo_root, EHashRepoType::Outputs);
			
			cerr << "Case " << to_std_string (input_test_case_hash.mid (0, 16)) << " (" << to_std_string (pretty_print_millis (test_case_input.time_ms)) << ")" << endl;
		}
		
		// Verify output files. You can't specify outputs directly, so this must
		// be done if we're using a base case.
		
		reference_wrapper <FileNameAndHash> files [] = {
			test_case_input.outputs.timing_log,
			test_case_input.outputs.curl_log,
		};
		
		bool any_failed = false;
		
		for (FileNameAndHash & fnah: files) {
			if (fnah.rehash ()) {
				// Good
			}
			else {
				cerr << "Hash failed: " << fnah.sha256 () << endl;
				any_failed = true;
			}
		}
		
		if (! any_failed) {
			//qDebug() << "All hashes passed, ready to test";
		}
		else {
			return EvaluatedRunResults ();
		}
	}
	
	if (! cli_args.compare_with.empty ()) {
		if (! using_base) {
			cerr << "Can't use --compare-with without either --use-test-case or --use-test-case-hash" << endl;
			return EvaluatedRunResults ();
		}
		
		// This can never be hashed, so don't worry about it.
		const auto actual_test_case = test_case_from_file (cli_args.compare_with);
		
		evaluate_logs (test_case_input.outputs, actual_test_case.outputs);
		
		return EvaluatedRunResults ();
	}
	
	bool any_inputs_failed = false;
	
	if (cli_args.virtu_alert_commit.empty ()) {
		cerr << "Command line didn't specify --virtu-alert-commit. Panicking." << endl;
		return EvaluatedRunResults ();
	}
	
	const auto alert_package_filename = build_alert_commit (
		to_qstring (cli_args.tester_root), 
		cli_args.virtu_alert_commit
	);
	
	if (alert_package_filename.isEmpty ()) {
		return EvaluatedRunResults ();
	}
	
	StringRefPair pairs [] = {
		{cli_args.inputs.oni, test_case_input.inputs.oni, "--oni"},
		{cli_args.inputs.numpad, test_case_input.inputs.numpad, "--numpad"},
		{cli_args.inputs.dynamic_settings, test_case_input.inputs.dynamic_settings, "--dynamic-settings"},
		{cli_args.inputs.local_settings, test_case_input.inputs.local_settings, "--local-settings"},
	};
	
	if (! cli_args.inputs.oni.empty ()) {
		// If the user specified a video, give it the full hour to run
		test_case_input.time_ms = 3600 * 1000;
	}
	
	for (auto & pair: pairs) {
		const bool specified_on_cli = ! pair.a.empty ();
		
		if (specified_on_cli) {
			pair.b = FileNameAndHash::from_file (pair.a);
			pair.b.rehash ();
		}
		else if (using_base) {
			const auto rehashed = pair.b.rehashed ();
			
			if (pair.b.sha256 () == rehashed.sha256 ()) {
				// Good
			}
			else {
				cerr << "Hash failed. " << pair.b.filename () << endl;
				any_inputs_failed = true;
			}
		}
		else {
			cerr << "Command line didn't specify " << pair.name << " and there's no base file. Panicking." << endl;
			any_inputs_failed = true;
		}
	}
	
	if (any_inputs_failed) {
		return EvaluatedRunResults ();
	}
	
	TestCase test_case_output = test_case_input;
	
	const CliVersion cli_version (cli_args.cli_version);
	
	// For debugging - Remove later
	if (false && cli_args.make_events_from_numpad) {
		make_events_from_numpad (
			to_qstring (test_case_output.inputs.numpad.filename ()),
			to_qstring (test_case_output.outputs.curl_log.filename () + ".temp"),
			to_qstring (test_case_output.outputs.timing_log.filename () + ".temp")
		);
	}
	
	const auto temp_dir = get_temp_dir (to_qstring (cli_args.tester_root));
	const auto log_base_name = temp_dir + "/" + timestamp;
	set_output_temp_dir (test_case_output, log_base_name);
	
	const RunnableBranch branch {
		alert_package_filename,
		cli_version,
		branch_local_settings,
	};
	
	const auto run_results = run_virtualert (
		test_case_output, 
		branch,
		to_qstring (cli_args.tester_root),
		test_case_input.time_ms,
		log_base_name,
		QStringList (),
		cli_args.forward_alert_output
	);
	
	test_case_output.outputs.curl_log.rehash ();
	test_case_output.outputs.timing_log.rehash ();
	
	if (run_results.reason != RunExitReason::Finished) {
		return EvaluatedRunResults (run_results);
	}
	
	test_case_output.time_ms = run_results.elapsed_time;
	
	if (cli_args.make_events_from_numpad) {
		make_events_from_numpad (
			to_qstring (test_case_output.inputs.numpad.filename ()),
			to_qstring (test_case_output.outputs.curl_log.filename ()),
			to_qstring (test_case_output.outputs.timing_log.filename ())
		);
	}
	
	write_test_case (
		test_case_output,
		timestamp,
		input_test_case_hash,
		cli_args.create_test_case,
		temp_dir
	);
	
	if (using_base) {
		// If we have a base test case, evaluate our run against that. This
		// is redundant sometimes but it doesn't take much time and it keeps the CLI simpler.
		
		const auto logs_result = evaluate_logs (test_case_input.outputs, test_case_output.outputs);
		if (! cli_args.endless) {
			logs_result.print (cout);
		}
		
		return EvaluatedRunResults (run_results, logs_result);
	}
	
	return EvaluatedRunResults (run_results);
}

}

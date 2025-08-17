#include "tester/endless.h"

#include <iostream>
#include <string>

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QThread>
#include <QVector>

#include "json.hpp"

#include "tester/config.h"
#include "tester/hash-repo.h"
#include "tester/qstring-conversions.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"
#include "tester/tester.h"
#include "tester/time-format.h"

namespace AlertTester {

using json = nlohmann::json;
using namespace std;

void log (
	const QString & tester_root, 
	const QString & machine_id,
	const QDateTime & now, 
	const QString & line
) {
	const auto date_s = now.toString ("yyyy-MM-MMM-dd");
	
	QFile f (QString ("%1/daemon-output/%2-%3.txt").arg (tester_root, date_s, machine_id));
	f.open (QFile::WriteOnly | QFile::Append);
	
	f.write ((line + "\n").toUtf8 ());
}

void pull_test_cases (const QString & tester_root) {
	QProcess git_process;
	git_process.setWorkingDirectory (tester_root);
	
	const QStringList args = {
		"pull",
		"--ff-only",
	};
	
	git_process.start ("git", args);
	
	// Wait up to 20 minutes to pull test cases and data
	
	git_process.waitForFinished (20 * 60 * 1000);
	git_process.kill ();
	git_process.waitForFinished (10 * 1000);
}

void run_test_case (
	const QString & tester_root,
	const QString & machine_id,
	const QString & /*cycle_start_time*/,
	const TestCaseHash & test_case,
	const Branch & branch
) {
	const auto version = rev_parse (branch.commitish);
	
	const auto now = QDateTime::currentDateTime ();
	const auto date_and_time = now.toString (time_format);
	
	CommandLineArgs cli_args;
	cli_args.tester_root = to_std_string (tester_root);
	cli_args.use_test_case_hash = to_std_string (test_case.hash);
	cli_args.virtu_alert_commit = to_std_string (version);
	cli_args.cli_version = branch.cli_version;
	cli_args.inject_timestamp = to_std_string (date_and_time);
	cli_args.endless = true;
	
	const auto results = run_test_and_evaluate (cli_args, branch.local_settings);
	
	QString test_run_outcome = "failed";
	const auto failure_reason = results.failure_reason ();
	
	{
		const auto case_prefix = test_case.hash.mid (0, 16);
		const auto version_prefix = version.mid (0, 16);
	
		if (results.passed ()) {
			cerr << (char)27 << "[32m" << "    passed" << (char)27 << "[0m" << endl;
			
			test_run_outcome = "passed";
		}
		else {
			cerr << (char)27 << "[31m" << "FAILED - " << failure_reason << (char)27 << "[0m" << endl;
			
			test_run_outcome = "failed";
		}
	}
	
	//qDebug() << QString ("     alert_generating us / frame: %1").arg (results.avg_us_per_frame);
	//qDebug() << QString ("     fore_tracking us / frame: %1").arg (results.avg_us_fore_tracking);
	
	QStringList csv_columns = 
	{
		machine_id,
		date_and_time,
		version,
		branch.nickname,
		test_case.hash,
		test_case.nickname,
		test_run_outcome,
		QString::number (results.inner.avg_us_per_frame),
		QString::number (results.inner.avg_us_fore_tracking),
		to_qstring (failure_reason),
		to_qstring (branch.local_settings),
	};
	
	log (tester_root, machine_id, now, csv_columns.join (","));
}

void test_branch (
	const QString & tester_root,
	const QString & machine_id,
	const QString & cycle_start_time,
	const QVector <TestCaseHash> & cases,
	const Branch & branch
) {
	build_alert_commit (tester_root, branch.commitish.toUtf8 ().toStdString ());
	
	for (const auto & test_case: cases) {
		run_test_case (
			tester_root,
			machine_id,
			cycle_start_time,
			test_case,
			branch
		);
	}
}

QByteArray get_machine_id () {
	QFile machine_id_file ("/etc/machine-id");
	machine_id_file.open (QFile::ReadOnly);
	return machine_id_file.readAll ().trimmed ();
}

QString make_instance_id () {
	uint32_t random_id = 0;
	{
		QFile urandom ("/dev/urandom");
		urandom.open (QFile::ReadOnly);
		urandom.read ((char *)&random_id, sizeof (random_id));
	}
	return QString::number (random_id);
}

EndlessConfig load_endless_config (const QString & filename) {
	const auto json_s = string_from_file (to_std_string (filename));
	json cfg_json = json::parse (json_s);
	
	EndlessConfig cfg;
	
	const auto & cases = cfg_json ["cases"];
	const auto & branches = cfg_json ["branches"];
	
	for (const auto & test_case: cases) {
		TestCaseHash tc;
		
		tc.hash = to_qstring (test_case ["hash"]);
		tc.nickname = to_qstring (test_case ["nickname"]);
		
		cfg.cases.push_back (tc);
	}
	
	for (const auto & branch: branches) {
		Branch b;
		
		b.commitish = to_qstring (branch ["commitish"]);
		b.nickname = to_qstring (branch ["nickname"]);
		b.cli_version = branch ["cli_version"];
		
		const auto ls = branch.find ("local_settings");
		if (ls != branch.end () && (*ls).is_string ()) {
			b.local_settings = *ls;
		}
		
		cfg.branches.push_back (b);
	}
	
	return cfg;
}

int endless_mode (const CommandLineArgs & cli_args) {
	const QString tester_root (to_qstring (cli_args.tester_root));
	
	{
		QDir tester_dir (tester_root);
		
		tester_dir.mkdir ("temp-packages");
		tester_dir.mkdir ("daemon-output");
	}
	
	const auto machine_id = get_machine_id ();
	const auto tester_instance = make_instance_id ();
	
	QElapsedTimer monotonic;
	monotonic.start ();
	
	auto cycle_start = monotonic.elapsed ();
	
	const QString header = "# Machine ID, Cycle start time, Git version, version nickname, Test case hash, test case nickname, outcome, us per frame alert_generating, us per frame fore_tracking, failure reason, branch local settings";
	log (tester_root, machine_id, QDateTime::currentDateTime (), header);
	
	// moved outside while loop
	if (false) {
		cout << "Fetching test data..." << endl;
		
		pull_test_cases (tester_root);
	}
	
	EndlessConfig cfg;
	
	while (true) {
		try {
			cfg = load_endless_config (QString ("%1/endless-config.json").arg (tester_root));
		}
		catch (const nlohmann::json::exception & e) {
			cerr << "endless-config.json is not valid JSON:" << endl;
			cerr << e.what () << endl;
			cerr << "Sleeping 10 seconds..." << endl;
			
			QThread::sleep (10);
			
			continue;
		}
		
		cout << "Fetching VirtuAlert code..." << endl;
		fetch_remote ();
		
		const auto now = QDateTime::currentDateTime ();
		const auto cycle_start_time = now.toString (time_format);
		
		int64_t sum_ms = 0;
		for (const auto & test_case_hash: cfg.cases) {
			const auto test_case_root = to_std_string (tester_root + "/hash-repo/test-cases");
			const auto search_result = get_hash_repo_path (test_case_root, to_std_string (test_case_hash.hash));
			if (search_result.type != PrefixResultType::Found) {
				throw logic_error ("Can't find test case " + to_std_string (test_case_hash.hash));
			}
			
			const auto test_case_fn = test_case_root + "/" + search_result.name;
			const auto test_case = test_case_from_file (test_case_fn);
			
			sum_ms += test_case.time_ms;
		}
		
		if (cfg.cases.size () > 1) {
			cout << "Begin cycle... (" << to_std_string (pretty_print_millis (sum_ms * cfg.branches.size ())) << " total)" << endl;
		}
		
		for (const auto & branch: cfg.branches) {
			if (cfg.branches.size () > 1) {
				cout 
				<< "VirtuAlert " << to_std_string (branch.commitish) 
				<< " (" << to_std_string (branch.nickname) << ")" 
				<< endl;
			}
			
			//cout << "Begin branch... (" << to_std_string (pretty_print_millis (sum_ms)) << ")" << endl;
			
			test_branch (
				tester_root,
				machine_id,
				cycle_start_time,
				cfg.cases,
				branch
			);
		}
		
		auto cycle_end = monotonic.elapsed ();
		if (cfg.cases.size () > 1) {
			const auto cycle_line = QString ("Test cycle finished in %1 seconds").arg ((cycle_end - cycle_start) / 1000);
			qDebug() << cycle_line;
		}
		cycle_start = cycle_end;
	}
	
	return 0;
}

PrefixResult EndlessConfig::get_case_fn (const string & hash_repo_root, const QString needle) const 
{
	uint32_t matching_cases = 0;
	QString prefix;
	
	// First, see if the prefix can be found in endless-config.json.
	// This is the only way to decode nicknames, and it takes priority
	// for over whatever's in the repo.
	
	for (const auto & test_case: cases) {
		if (test_case.nickname.startsWith (needle) || test_case.hash.startsWith (needle)) {
			prefix = test_case.hash;
			matching_cases += 1;
		}
	}
	
	if (matching_cases >= 2) {
		cerr << "Error: " << matching_cases << " different cases in endless-config.json match that prefix." << endl;
		return PrefixResult {
			PrefixResultType::Ambiguous,
			"",
		};
	}
	
	// We either got 0 or 1 matching cases.
	// Either way, we're done with processing nicknames, so move into the hash repo/
	
	if (matching_cases == 0) {
		prefix = needle;
	}
	
	const auto test_case_root = hash_repo_root + "/test-cases";
	
	const auto prefix_result = get_hash_repo_path (
		test_case_root,
		to_std_string (prefix)
	);
	
	switch (prefix_result.type) {
		case PrefixResultType::NotFound:
			cerr << "No test case with that hash or nickname prefix found." << endl;
			return prefix_result;
		case PrefixResultType::Ambiguous:
			cerr << "Two or more test cases have that hash prefix." << endl;
			return prefix_result;
		case PrefixResultType::Found:
			matching_cases += 1;
			break;
		default:
			cerr << "Unknown PrefixResultType." << endl;
			break;
	}
	
	return PrefixResult { 
		PrefixResultType::Found,
		test_case_root + "/" + prefix_result.name,
	};
}

}

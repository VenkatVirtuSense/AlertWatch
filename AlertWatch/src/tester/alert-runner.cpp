#include "tester/alert-runner.h"

#include <iostream>
#include <sstream>

#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QProcess>
#include <QString>
#include <QStringList>

#include "tester/config.h"
#include "tester/hash-repo.h"
#include "tester/fps-log-reading.h"
#include "tester/qstring-conversions.h"
#include "tester/test-case-json.h"
#include "tester/xml-merge.h"

namespace AlertTester {

using namespace std;

RunResults::RunResults (RunExitReason r): 
	reason (r),
	elapsed_time (-1),
	avg_us_per_frame (-1),
	avg_us_fore_tracking (-1)
{}

QString pretty_print_millis (qint64 millis) {
	if (millis < 1000) {
		return QString ("%1 ms").arg (millis);
	}
	else if (millis < 60 * 1000) {
		return QString ("%1 s").arg (millis / 1000);
	}
	else if (millis < 3600 * 1000) {
		const auto minutes = millis / 1000 / 60;
		const auto seconds = (millis - minutes * 1000 * 60) / 1000;
		
		return QString ("%1 m %2 s").arg (minutes).arg (seconds);
	}
	else {
		const auto hours = millis / 1000 / 3600;
		const auto minutes = (millis - hours * 3600 * 1000) / 60 / 1000;
		
		return QString ("%1 h %2 m").arg (hours).arg (minutes);
	}
}

CliVersion::CliVersion (const string & s) {
	has_2019_11nov_18 = s == "2019-11Nov-18";
	has_2019_11nov_14 = s == "2019-11Nov-14" || has_2019_11nov_18;
}

bool unpack_alert (
	const QString & workingDir,
	const QString & alert_package_filename
) {
	// Prepare a blank testing folder
	// TODO: Handle errors
	
	{
		QProcess makeDirProcess;
		makeDirProcess.setProcessChannelMode (QProcess::ForwardedChannels);
		makeDirProcess.start ("bash", QStringList {
			"make-testing-dir.bash",
			workingDir,
		});
		// This should take about 1 second.
		makeDirProcess.waitForFinished (30 * 1000);
		makeDirProcess.kill ();
		makeDirProcess.waitForFinished (30 * 1000);
	}
	
	QFile::remove (workingDir + "/installed-version");
	QFile::remove (workingDir + "/VsAlertSettings.xml");
	
	{
		QProcess unpack_process;
		unpack_process.setWorkingDirectory (workingDir);
		unpack_process.setProcessChannelMode (QProcess::ForwardedChannels);
		unpack_process.start ("tar", QStringList {
			"--delay-directory-restore",
			"-xf",
			alert_package_filename,
		});
		
		// This should take about 1 second.
		unpack_process.waitForFinished (30 * 1000);
		unpack_process.kill ();
		unpack_process.waitForFinished (30 * 1000);
		
		if (unpack_process.exitStatus () != QProcess::NormalExit || unpack_process.exitCode () != 0) {
			cerr << "Failed to unpack VirtuAlert package " << to_std_string (alert_package_filename) << endl;
			return false;
		}
	}
	
	const auto versions = QDir (workingDir + "/versions").entryList (QDir::NoDotAndDotDot | QDir::Dirs);
	//qDebug() << versions;
	Q_ASSERT (versions.size () == 1);
	
	QFile::link ("versions/" + versions [0], workingDir + "/installed-version");
	QFile::link ("installed-version/Alert/VsAlertSettings.xml", workingDir + "/VsAlertSettings.xml");
	
	return true;
}

QProcessEnvironment make_alert_env () {
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
	
	const QString alert_depends ("installed-version/Alert/alert_dependencies");
	QStringList lib_path {
		alert_depends + "/opencv_3.4.7/lib",
		alert_depends + "/opencv_3.1.0_withOpenMP/lib",
		alert_depends + "/OpenNI-Linux-Arm-2.3/Redist",
	};

	auto detected_cameras = Utils::detect_cameras ();
	if (detected_cameras.femto_bolt || detected_camers.femto_mega) {
		lib_path.push_back (alert_depends + "/OrbbecK4a");
	}
	
	env.insert ("LD_LIBRARY_PATH", lib_path.join (":"));
	env.insert ("DISPLAY", ":0");
	
	return env;
}

struct Args {
	QStringList args;
	QString fps_bed_file;
	QString upf_fore_tracking_file;
};

Args make_oni_test_case_args (
	const TestCase & test_case,
	const CliVersion & cli_version,
	const QString & log_base_name
) {
	QStringList args = {
		"--oni-input",
		to_qstring (test_case.inputs.oni.untrusted_filename ()),
		"--numpad-input",
		to_qstring (test_case.inputs.numpad.untrusted_filename ()),
		"--curl-output",
		to_qstring (test_case.outputs.curl_log.untrusted_filename ()),
		"--timing-output",
		to_qstring (test_case.outputs.timing_log.untrusted_filename ()),
	};
	
	const QString fps_bed_file = log_base_name + " fps bed.csv";
	const QString upf_fore_tracking_file = log_base_name + " fore tracking timing.csv";
	
	if (cli_version.has_2019_11nov_14) {
		args.push_back ("--fps-bed-output");
		args.push_back (fps_bed_file);
		args.push_back ("--fps-chair-output");
		args.push_back (log_base_name + " fps chair.csv");
	}
	
	if (cli_version.has_2019_11nov_18) {
		args.push_back ("--fore-tracking-output");
		args.push_back (upf_fore_tracking_file);
	}
	
	return Args {
		args,
		fps_bed_file,
		upf_fore_tracking_file,
	};
}

int64_t progress_bar (QProcess & alert_process, int64_t timeout_ms) {
	const int progress_bar_size = 40;
	
	QElapsedTimer run_timer;
	run_timer.start ();
	
	while (run_timer.elapsed () < timeout_ms) {
		if (alert_process.waitForFinished (2000)) {
			break;
		}
		
		// Wipe the progress bar
		cerr << "\r";
		
		// Redraw the progress bar
		const auto time_elapsed = run_timer.elapsed ();
		const auto filled = progress_bar_size * time_elapsed / timeout_ms;
		const auto time_remaining_s = " " + to_std_string (pretty_print_millis (timeout_ms - time_elapsed)) + " ";
		const auto time_pos = progress_bar_size / 2 - time_remaining_s.size () / 2;
		
		// Draw everything before the text
		
		cerr << '[';
		
		for (int x = 1; x < (int)time_pos; x++) {
			if (x < filled) {
				cerr << "#";
			}
			else {
				cerr << " ";
			}
		}
		
		// Draw the text
		
		cerr << time_remaining_s;
		
		// Draw everything after the text
		
		for (int x = time_pos + time_remaining_s.size (); x < progress_bar_size - 1; x++) {
			if (x < filled) {
				cerr << "#";
			}
			else {
				cerr << " ";
			}
		}
		
		cerr << ']';
		
		cerr.flush ();
	}
	
	alert_process.waitForFinished (10000);
	
	// Wipe the progress bar to save output lines
	cerr << "\r";
	for (int x = 0; x < progress_bar_size; x++) {
		cerr << " ";
	}
	cerr << "\r";
	cerr.flush ();
	
	return run_timer.elapsed ();
}

bool setup_settings_files (
	const TestCase & test_case, 
	const QString & workingDir, 
	const string & branch_local_settings_path
) {
	const auto dynamic_settings_src = to_qstring (test_case.inputs.dynamic_settings.untrusted_filename ());
	const QString dynamicSettingsRam = "/run/virtualert/dynamicSettings.xml";
	QFile::remove (dynamicSettingsRam);
	QFile::remove ("/run/virtualert/dynamicSettings-notifications.xml");
	QFile::remove ("/run/virtualert/dynamicSettings-config.xml");
	
	if (! QFile::copy (dynamic_settings_src, dynamicSettingsRam)) {
		qDebug() << "Couldn't copy dynamicSettings.xml to RAM (/run/virtualert)" << dynamic_settings_src;
		return false;
	}
	
	const QString local_settings_path (workingDir + "/VsAlertSettings-local.xml");
	
	QFile::remove (local_settings_path);
	if (branch_local_settings_path.empty ()) {
		if (! QFile::copy (to_qstring (test_case.inputs.local_settings.untrusted_filename ()), local_settings_path)) {
			qDebug() << "Couldn't copy VsAlertSettings-local.xml";
			return false;
		}
	}
	else {
		const auto merged_xml = merge_xml_files (test_case.inputs.local_settings.untrusted_filename (), branch_local_settings_path);
		QFile f (local_settings_path);
		if (! f.open (QFile::WriteOnly)) {
			qDebug() << "Couldn't write VsAlertSettings-local.xml";
			return false;
		}
		f.write (merged_xml.c_str (), merged_xml.size ());
	}
	
	return true;
}

RunResults run_virtualert (
	const TestCase & test_case, 
	const RunnableBranch & branch,
	const QString & tester_root,
	int64_t timeout_ms,
	const QString & log_base_name,
	const QStringList & other_args,
	bool forward_alert_output
) {
	const auto & alert_package_filename = branch.alert_package_filename;
	const auto & cli_version = branch.cli_version;
	
	const QString workingDir = tester_root + "/VirtuAlertTesting";
	
	if (! unpack_alert (workingDir, alert_package_filename)) {
		return RunResults (RunExitReason::VersionUnpackError);
	}
	
	QProcess alert_process;
	
	alert_process.setWorkingDirectory (workingDir);
	alert_process.setProcessEnvironment (make_alert_env ());
	if (forward_alert_output) {
		alert_process.setProcessChannelMode (QProcess::ForwardedChannels);
	}
	
	string branch_local_settings_path;
	if (! branch.local_settings.empty ()) {
		branch_local_settings_path = get_hash_repo_path (to_std_string (tester_root) + "/hash-repo", EHashRepoType::Inputs, branch.local_settings);
	}
	
	if (! setup_settings_files (test_case, workingDir, branch_local_settings_path)) {
		return RunResults (RunExitReason::FileSetupError);
	}
	
	auto args = make_oni_test_case_args (
		test_case,
		cli_version,
		log_base_name
	);
	
	args.args += other_args;
	
	alert_process.start (workingDir + "/installed-version/Alert/VirtuAlertOrbbec", args.args);
	
	const auto elapsed_time = progress_bar (alert_process, timeout_ms);
	
	if (alert_process.state () == QProcess::Running) {
		// Crash VirtuAlert - This is not considered a failure
		
		alert_process.kill ();
	}
	else if (alert_process.exitStatus () != QProcess::NormalExit) {
		qDebug() << "Alert process crashed";
		qDebug() << args.args;
		
		QFile out_file (log_base_name + " stdout.txt");
		out_file.open (QFile::WriteOnly);
		
		out_file.write (alert_process.readAllStandardOutput ());
		
		QFile err_file (log_base_name + " stderr.txt");
		err_file.open (QFile::WriteOnly);
		
		err_file.write (alert_process.readAllStandardError ());
		
		return RunResults (RunExitReason::AlertCrashed);
	}
	
	RunResults results (RunExitReason::Finished);
	results.elapsed_time = elapsed_time;
	results.avg_us_per_frame = -1;
	results.avg_us_fore_tracking = -1;
	
	if (cli_version.has_2019_11nov_14) {
		const auto fps_result = read_fps_log (to_std_string (args.fps_bed_file));
		results.avg_us_per_frame = fps_result.avg_us_per_frame ();
	}
	
	if (cli_version.has_2019_11nov_18) {
		const auto r = read_elapsed_time_log (to_std_string (args.upf_fore_tracking_file));
		results.avg_us_fore_tracking = r.avg_us_per_frame ();
	}
	
	return results;
}

}

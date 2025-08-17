#pragma once

#include <stdint.h>

#include <QString>

namespace AlertTester {

using namespace std;

struct CommandLineArgs;
struct TestCase;

enum class RunExitReason {
	UnknownError,
	SomeoneElsesFault,
	Finished,
	VersionUnpackError,
	FileSetupError,
	AlertCrashed,
	CalibrationCacheHit,
};

QString pretty_print_millis (qint64 millis);

struct RunResults {
	RunExitReason reason;
	
	int64_t elapsed_time;
	
	// Measured from task_alert_generating
	int64_t avg_us_per_frame;
	
	int64_t avg_us_fore_tracking;
	
	RunResults (RunExitReason);
};

struct CliVersion {
	bool has_2019_11nov_18;
	bool has_2019_11nov_14;
	
	CliVersion (const string & s);
};

// Like in endless.h but with everything parsed out and ready to go

struct RunnableBranch {
	QString alert_package_filename;
	CliVersion cli_version;
	
	// Prefix of hash, or empty if unused
	
	string local_settings;
};

// Some of the files in test_case will be overwritten: This should be
// the test_case_output struct

RunResults run_virtualert (
	const TestCase & test_case,
	const RunnableBranch & branch,
	const QString & tester_root,
	int64_t timeout_ms,
	const QString & log_base_name,
	const QStringList & other_args,
	bool forward_alert_output
);

}

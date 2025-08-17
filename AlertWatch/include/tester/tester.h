#pragma once

#include <string>

#include "tester/alert-runner.h"
#include "tester/evaluate-logs.h"

namespace AlertTester {

using namespace std;

struct AlertTesterConfig;
struct CommandLineArgs;

// Fetches VirtuAlert Git stuff from the default remote

void fetch_remote ();

// Parses commitish string for VirtuAlert, e.g.
// rev_parse ("dev") -> 83c1463ed186d9b306bb02094c38ed7d3f4b5c22
// rev_prase ("83c1463") -> 83c1463ed186d9b306bb02094c38ed7d3f4b5c22

QString rev_parse (const QString & branch);

// Produced after comparing to a previous test run, if one was specified

struct EvaluatedRunResults {
	// TODO: Replace this with a reason enum
	bool unexplained_failure;
	RunResults inner;
	CurlLogResult curl_results;
	
	EvaluatedRunResults ();
	EvaluatedRunResults (RunResults);
	EvaluatedRunResults (RunResults, CurlLogResult);
	
	bool passed () const;
	string failure_reason () const;
};

QString build_alert_commit (
	const QString & tester_root,
	const string & virtu_alert_commit
);

QString get_temp_dir (const QString & tester_root);
void set_output_temp_dir (
	TestCase & test_case_output,
	const QString & log_base_name
);

EvaluatedRunResults run_test_and_evaluate (const CommandLineArgs & args, const string & branch_local_settings);
int modify_test_case (const CommandLineArgs & args, const string & modify_test_case);
int show_test_case (const CommandLineArgs & args, const string & show_test_case);

// Platform-specific

QString virtu_alert_repo ();
QString alert_watch_repo ();
QString platform_name ();
string default_tester_root ();

}

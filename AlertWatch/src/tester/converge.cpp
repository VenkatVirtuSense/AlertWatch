#include <algorithm>
#include <iostream>
#include <string>
#include <utility>

#include <QDateTime>
#include <QFile>

#include "tester/curl-log-reading.h"
#include "tester/endless.h"
#include "tester/qstring-conversions.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"
#include "tester/tester.h"
#include "tester/time-format.h"

namespace AlertTester {

using namespace std;

struct ConvergeRunner {
	TestCase test_case_input;
	TestCase test_case_output;
	QString alert_package_filename;
	string tester_root;
	QString debug_file;
	
	bool run (int64_t skip) {
		const auto temp_dir = get_temp_dir (to_qstring (tester_root));
		const auto timestamp = QDateTime::currentDateTime ().toString (time_format);
		const auto log_base_name = temp_dir + "/" + timestamp;
		set_output_temp_dir (test_case_output, log_base_name);
		
		const RunnableBranch branch {
			alert_package_filename,
			CliVersion ("2019_11nov_18"),
			string (),
		};
		
		const auto run_results = run_virtualert (
			test_case_output,
			branch,
			to_qstring (tester_root),
			test_case_output.time_ms - skip,
			log_base_name,
			QStringList {
				"--debug-input-file",
				debug_file,
				"--debug-input-skip",
				QString::number (skip),
			},
			false
		);
		
		if (run_results.reason != RunExitReason::Finished) {
			cerr << "Failed to converge at " << skip << " ms - bad exit reason" << endl;
			return false;
		}
		
		test_case_output.outputs.curl_log.rehash ();
		test_case_output.outputs.timing_log.rehash ();
		
		const auto logs_result = evaluate_logs (
			test_case_input.outputs,
			test_case_output.outputs,
			skip
		);
		if (! logs_result.passed ()) {
			cerr << "Failed to converge at " << skip << " ms - Logs didn't match" << endl;
			return false;
		}
		
		cerr << "Converged at " << skip << " ms" << endl;
		
		return true;
	}
};

int converge (
	const string & tester_root,
	const string & virtu_alert_commit,
	const string & test_case_hash_or_nick
) {
	if (virtu_alert_commit.empty ()) {
		cerr << "--converge-test-case requires --virtu-alert-commit" << endl;
		return 1;
	}
	
	const auto endless_config = load_endless_config (QString ("%1/endless-config.json").arg (to_qstring (tester_root)));
	
	const auto needle = to_qstring (test_case_hash_or_nick);
	const auto prefix_result = endless_config.get_case_fn (tester_root + "/hash-repo", needle);
	
	switch (prefix_result.type) {
		case PrefixResultType::Found:
			break;
		default:
			return 1;
	}
	
	const auto test_case_input_fn = prefix_result.name;
	
	const auto input_test_case_s = string_from_file (test_case_input_fn);
	auto test_case_input = test_case_from_string (input_test_case_s);
	
	const QString alert_package_filename = build_alert_commit (
		to_qstring (tester_root),
		virtu_alert_commit
	);
	
	if (alert_package_filename.isEmpty ()) {
		cerr << "Couldn't build VirtuAlert commitish " << virtu_alert_commit << endl;
		return 1;
	}
	
	// Locate everything in our hash repo
	
	// TODO: DRY, cookie k077Ms+MlcsE
	
	auto & inputs = test_case_input.inputs;
	auto & outputs = test_case_input.outputs;
	
	const pair <FileNameAndHash &, EHashRepoType> fnahs [] = {
		{inputs.oni, EHashRepoType::Oni},
		{inputs.numpad, EHashRepoType::Inputs},
		{inputs.dynamic_settings, EHashRepoType::Inputs},
		{inputs.local_settings, EHashRepoType::Inputs},
		
		{outputs.curl_log, EHashRepoType::Outputs},
		{outputs.timing_log, EHashRepoType::Outputs},
	};
	
	for (const auto & fnah: fnahs) {
		use_hash_repo (fnah.first, tester_root + "/hash-repo", fnah.second);
	}
	
	auto test_case_output = test_case_input;
	
	const auto curl_log = sync_curl_requests (
		to_qstring (outputs.curl_log.filename ()), 
		to_qstring (outputs.timing_log.filename ())
	);
	
	bool any_alerts = false;
	int64_t first_timestamp = 0;
	
	for (const auto & request: curl_log.requests) {
		if (request.action == "alert") {
			if (! any_alerts) {
				any_alerts = true;
				first_timestamp = request.oniTimestamp;
			}
		}
	}
	
	if (! any_alerts) {
		cerr << "Can't converge a test case that has no expected alerts" << endl;
		return 1;
	}
	
	// Transcode to debug format
	
	const QString debug_file (to_qstring (tester_root) + "/temp-debug-file-MhzNrO-" + to_qstring (test_case_output.inputs.oni.sha256 ().substr (0, 16)) + ".debug");
	
	const auto temp_dir = get_temp_dir (to_qstring (tester_root));
	const auto timestamp = QDateTime::currentDateTime ().toString (time_format);
	const auto log_base_name = temp_dir + "/" + timestamp;
	set_output_temp_dir (test_case_output, log_base_name);
	
	if (! QFile::exists (debug_file)) {
		const QString debug_file_temp = debug_file + ".temp";
		
		const RunnableBranch branch {
			alert_package_filename,
			CliVersion ("2019_11nov_18"),
			string (),
		};
		
		run_virtualert (
			test_case_output, 
			branch,
			to_qstring (tester_root),
			test_case_output.time_ms,
			log_base_name,
			QStringList {
				"--debug-output-file",
				debug_file_temp,
			},
			false
		);
		
		QFile::remove (debug_file);
		QFile::rename (debug_file_temp, debug_file);
	}
	
	cerr << "First alert is at " << first_timestamp << endl;
	
	
	const int64_t convergence_thresh = 1000;
	int64_t steps_needed = 0;
	
	for (int64_t interval = first_timestamp; interval >= convergence_thresh; interval /= 2)
	{
		steps_needed += 1;
	}
	
	// Binary search
	int64_t min = 0;
	int64_t max = first_timestamp;
	int64_t pivot = (min + max) / 2;
	
	ConvergeRunner runner {
		test_case_input,
		test_case_output,
		alert_package_filename,
		tester_root,
		debug_file,
	};
	
	// Verify that we can converge from 0 ms
	
	if (! runner.run (0)) {
		cerr << "Error: Can't converge at 0" << endl;
		return 1;
	}
	if (runner.run (first_timestamp)) {
		cerr << "Error: Converged at max" << endl;
		return 1;
	}
	
	while (max - min >= convergence_thresh) {
		cerr << steps_needed << " steps left" << endl;
		steps_needed -= 1;
		
		if (runner.run (pivot)) {
			min = pivot;
		}
		else {
			max = pivot;
		}
		pivot = (min + max) / 2;
	}
	
	cerr << "Convergence is between " << min << " and " << max << " ms" << endl;
	cerr << "(" << first_timestamp - max << " to " << first_timestamp - min << " before first alert)" << endl;
	
	return 0;
}

}

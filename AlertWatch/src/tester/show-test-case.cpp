#include <iostream>
#include <utility>

#include <QByteArray>

#include "tester/config.h"
#include "tester/curl-log-reading.h"
#include "tester/endless.h"
#include "tester/hash-repo.h"
#include "tester/qstring-conversions.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"

namespace AlertTester {

using namespace std;

int show_test_case (const CommandLineArgs & cli_args, const string & show_test_case)
{
	const auto hash_repo_root = cli_args.hash_repo ();
	
	const auto endless_config = load_endless_config (QString ("%1/endless-config.json").arg (to_qstring (cli_args.tester_root)));
	
	const auto needle = to_qstring (show_test_case);
	const auto prefix_result = endless_config.get_case_fn (hash_repo_root, needle);
	
	switch (prefix_result.type) {
		case PrefixResultType::Found:
			break;
		default:
			return 1;
	}
	
	const auto test_case_input_fn = prefix_result.name;
	
	cout << "JSON for test case is " << test_case_input_fn << endl;
	
	const auto input_test_case_s = string_from_file (test_case_input_fn);
	auto test_case_input = test_case_from_string (input_test_case_s);
	
	cout << "Test case lasts " << test_case_input.time_ms << " milliseconds" << endl;
	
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
		use_hash_repo (fnah.first, hash_repo_root, fnah.second);
	}
	
	cout << endl;
	
	const pair <const FileNameAndHash &, string> descs [] = {
		{inputs.oni, ".oni depth video"},
		{inputs.numpad, ".csv synced numpad"},
		{inputs.dynamic_settings, ".xml dynamic settings"},
		{inputs.local_settings, ".xml local settings"},
		
		{outputs.curl_log, ".csv expected curl log"},
		{outputs.timing_log, ".csv timing log"},
	};
	
	for (const auto & desc: descs) {
		cout << "  " << desc.second << " is " << desc.first.filename () << endl;
	}
	
	cout << endl;
	
	cout << "Curl requests:" << endl;
	
	const auto curl_log = sync_curl_requests (
		to_qstring (outputs.curl_log.filename ()), 
		to_qstring (outputs.timing_log.filename ())
	);
	
	for (const auto & request: curl_log.requests) {
		cout << "  " << request.oniTimestamp << " " << request.action << endl;
	}
	
	return 0;
}

}

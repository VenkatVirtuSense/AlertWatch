#include <iostream>
#include <utility>

#include <QDateTime>

#include "tester/config.h"
#include "tester/endless.h"
#include "tester/hash-repo.h"
#include "tester/qstring-conversions.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"
#include "tester/time-format.h"

namespace AlertTester {

using namespace std;

int modify_test_case (const CommandLineArgs & cli_args, const string & modify_test_case) {
	// Load test case from hash or nickname
	
	const auto hash_repo_root = cli_args.hash_repo ();
	
	const auto endless_config = load_endless_config (QString ("%1/endless-config.json").arg (to_qstring (cli_args.tester_root)));
	
	const auto needle = to_qstring (modify_test_case);
	const auto prefix_result = endless_config.get_case_fn (hash_repo_root, needle);
	
	switch (prefix_result.type) {
		case PrefixResultType::Found:
			break;
		default:
			return 1;
	}
	
	const auto test_case_input_fn = prefix_result.name;
	
	cout << "File for test case is " << test_case_input_fn << endl;
	
	const auto input_test_case_s = string_from_file (test_case_input_fn);
	auto test_case = test_case_from_string (input_test_case_s);
	const auto input_test_case_hash = get_hash_of_string (input_test_case_s);
	
	// Apply new inputs
	
	const auto & cli_in = cli_args.inputs;
	auto & test_in = test_case.inputs;
	
	const pair <const string &, FileNameAndHash &> pairs [] = {
		{cli_in.oni, test_in.oni},
		{cli_in.numpad, test_in.numpad},
		{cli_in.dynamic_settings, test_in.dynamic_settings},
		{cli_in.local_settings, test_in.local_settings},
	};
	
	for (const auto & p: pairs) {
		if (p.first.empty ()) {
			continue;
		}
		
		p.second = FileNameAndHash::from_file (p.first);
		p.second.rehash ();
	}
	
	// Re-freeze
	
	const auto timestamp = QDateTime::currentDateTime ().toString (time_format);
	
	const auto json_s = test_case_to_json (
		test_case,
		to_std_string (timestamp),
		to_std_string (input_test_case_hash)
	).dump () + "\n";
	copy_string_into_hash_repo (json_s, hash_repo_root, EHashRepoType::TestCases);
	
	const auto hash = get_hash_of_string (json_s).toStdString ();
	
	cout << "Modified " << test_case_input_fn << " and froze new test case " << hash << endl;
	
	return 0;
}

}

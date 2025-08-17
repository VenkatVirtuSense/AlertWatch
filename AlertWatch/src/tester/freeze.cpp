#include "tester/freeze.h"

#include <iostream>

#include "tester/hash-repo.h"
#include "tester/read-file.h"
#include "tester/test-case-json.h"

namespace AlertTester {

using namespace std;

int freeze (const string & test_case_fn, const string & dest_hash_repo) {
	// Load test case
	const FileNameHashAndContent fnhac (test_case_fn);
	const auto test_case_s = string_from_file (test_case_fn);
	const auto test_case = test_case_from_string (fnhac.content ());
	
	// Verify hashes on all referenced files
	
	const FileNameAndHash files [] = {
		test_case.inputs.oni,
		test_case.inputs.numpad,
		test_case.inputs.dynamic_settings,
		test_case.inputs.local_settings,
		
		test_case.outputs.timing_log,
		test_case.outputs.curl_log,
	};
	
	bool any_failed = false;
	
	for (const auto & pair: files) {
		if (file_matches_hash (pair)) {
			// Good
		}
		else {
			cerr << "Hash failed: " << pair.filename () << endl;
			any_failed = true;
		}
	}
	
	if (! any_failed) {
		//qDebug() << "All hashes passed, ready to test";
	}
	else {
		cerr << "Test case NOT frozen." << endl;
		return 1;
	}
	
	// Copy everything into the repoes
	
	const auto fnah = fnhac.fnah ();
	
	copy_into_hash_repo (fnah, dest_hash_repo, EHashRepoType::TestCases);
	
	const auto & inputs = test_case.inputs;
	
	copy_into_hash_repo (inputs.oni, dest_hash_repo, EHashRepoType::Oni);
	copy_into_hash_repo (inputs.numpad, dest_hash_repo, EHashRepoType::Inputs);
	copy_into_hash_repo (inputs.dynamic_settings, dest_hash_repo, EHashRepoType::Inputs);
	copy_into_hash_repo (inputs.local_settings, dest_hash_repo, EHashRepoType::Inputs);
	
	const auto & outputs = test_case.outputs;
	
	copy_into_hash_repo (outputs.timing_log, dest_hash_repo, EHashRepoType::Outputs);
	copy_into_hash_repo (outputs.curl_log, dest_hash_repo, EHashRepoType::Outputs);
	
	cout << fnah.sha256 () << " frozen." << endl;
	
	return 0;
}

}

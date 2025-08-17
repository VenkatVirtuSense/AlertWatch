#include "tester/test-case-json.h"

#include "tester/hash-repo.h"
#include "tester/read-file.h"

namespace AlertTester {

using nlohmann::json;
using namespace std;

json hash_file_to_json (const FileNameAndHash & fnah) {
	return json {
		{"sha256", fnah.sha256 ()},
		{"name", fnah.untrusted_filename ()},
	};
}

// Used for create_test_case

json test_case_to_json (
	const TestCase & test_case,
	const string & local_time,
	const string & parent
) {
	const TestInputs & inputs = test_case.inputs;
	const TestOutputs & outputs = test_case.outputs;
	
	return json {
		{"comment", test_case.comment},
		{"inputs", {
			{"oni", hash_file_to_json (inputs.oni)},
			{"numpad", hash_file_to_json (inputs.numpad)},
			{"dynamic_settings", hash_file_to_json (inputs.dynamic_settings)},
			{"local_settings", hash_file_to_json (inputs.local_settings)},
		}},
		{"outputs", {
			{"timing_log", hash_file_to_json (outputs.timing_log)},
			{"curl_log", hash_file_to_json (outputs.curl_log)},
		}},
		{"time_ms", test_case.time_ms},
		{"metadata", {
			{"local_time", local_time},
			{"parent", parent},
		}},
		
		// Something new I'm trying
		// The version is a regular version followed by a design-time random
		// number. If you update the version, also make a new random number
		// with 8 bytes of entropy.
		// This way it should be easier to search for any code that generates
		// these files, if you see this number in the wild it's unlikely to have
		// come from anywhere else.
		
		{"version", "1-4o1+iufTBNI="},
	};
}

// Used for use_test_case

FileNameAndHash filename_and_hash_from_json (const json & j) {
	return FileNameAndHash::from_untrusted (
		j ["name"],
		j ["sha256"]
	);
}

TestCase test_case_from_json (const json & j) {
	TestCase result;
	TestInputs & inputs = result.inputs;
	TestOutputs & outputs = result.outputs;
	
	const json & j_inputs = j ["inputs"];
	const json & j_outputs = j ["outputs"];
	
	result.comment = j ["comment"];
	result.time_ms = j ["time_ms"];
	inputs.oni = filename_and_hash_from_json (j_inputs ["oni"]);
	inputs.numpad = filename_and_hash_from_json (j_inputs ["numpad"]);
	inputs.dynamic_settings = filename_and_hash_from_json (j_inputs ["dynamic_settings"]);
	inputs.local_settings = filename_and_hash_from_json (j_inputs ["local_settings"]);
	
	outputs.timing_log = filename_and_hash_from_json (j_outputs ["timing_log"]);
	outputs.curl_log = filename_and_hash_from_json (j_outputs ["curl_log"]);
	
	return result;
}

TestCase test_case_from_string (const string & s) {
	return test_case_from_json (json::parse (s));
}

TestCase test_case_from_file (const string & fn) {
	const auto s = string_from_file (fn);
	const auto j = json::parse (s);
	
	return test_case_from_json (j);
}

}

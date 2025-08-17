#pragma once

#include <string>

#include "json.hpp"

#include "config.h"
#include "file-name-and-hash.h"

namespace AlertTester {

using namespace nlohmann;
using namespace std;

// Used for create_test_case

json test_case_to_json (
	const TestCase & test_case,
	const string & local_time,
	const string & parent
);

// Used for use_test_case

FileNameAndHash filename_and_hash_from_json (const json & j) ;
TestCase test_case_from_json (const json & j);
TestCase test_case_from_string (const string & s);
TestCase test_case_from_file (const string & fn);

}

#pragma once

#include <string>

// Functions for merging layers of VirtuAlert's XML configs

namespace AlertTester {

using namespace std;

string merge_xml_files (const string & base_path, const string & override_path);
int test_xml_merge ();

}

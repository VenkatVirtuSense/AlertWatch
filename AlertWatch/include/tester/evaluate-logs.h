#pragma once

#include <ostream>
#include <stdint.h>
#include <string>
#include <vector>

namespace AlertTester {

using namespace std;

struct TestOutputs;

enum class ELogIssueType {
	// Fatal errors
	
	Missing,     // An expected event was in the known-good log but _missing_ from the actual log
	Unexpected,  // An _unexpected_ event was in the actual log but not in the known-good log
	
	// Non-fatal warnings
	
	Matches,
};

// Oh how I wish every day that C++ would have tagged unions like Rust.

struct CurlLogIssue {
	ELogIssueType type;
	
	string action;
	int32_t actual_i;
	int32_t expected_i;
	
	// Milliseconds
	int64_t time_diff;
};

struct CurlLogResult {
	vector <CurlLogIssue> issues;
	
	CurlLogResult ();
	
	// Pass / fail. Issues are valid either way.
	bool passed () const;
	void print (ostream & os) const;
};

CurlLogResult evaluate_logs (
	const TestOutputs & expected_files, 
	const TestOutputs & actual_files
);

CurlLogResult evaluate_logs (
	const TestOutputs & expected_files, 
	const TestOutputs & actual_files,
	int64_t skip
);

}

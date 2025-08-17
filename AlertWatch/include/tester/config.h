#pragma once

#include "tester/file-name-and-hash.h"

namespace AlertTester {

// This is okay within a namespace.
using namespace std;

// Humans will want to name these and move them around, so these are all
// filename-SHA256 pairs, similar to the VstBalance updater manifest files.

struct TestInputs {
	// TODO: Someday we might add a feature to skip into the middle of a video file
	// and then play a slice of it. That would have to be considered part of the input.
	FileNameAndHash oni;
	FileNameAndHash numpad;
	FileNameAndHash dynamic_settings;
	FileNameAndHash local_settings;
};

// I don't anticipate humans will need to touch these much.
// AlertTester will generate them when writing a test run JSON
// (which is always written) and then retrieve them by filename or hash.

struct TestOutputs {
	FileNameAndHash timing_log;
	FileNameAndHash curl_log;
};

// I feel like the version of AlertTester must also be considered an input,
// but there isn't a good place to put it yet.

struct TestCase {
	std::string comment;
	TestInputs inputs;
	TestOutputs outputs;
	int64_t time_ms;
};

struct CommandLineInputs {
	std::string oni;
	std::string numpad;
	std::string dynamic_settings;
	std::string local_settings;
};

// Optionals are kind of a pain in C++, so I'm going
// to treat empty strings as null, instead of using an optional.
// Most of the strings are filenames anyway, and empty filenames
// are not commonly used.

struct CommandLineArgs {
	// The directory to use as root for the hash repo and temp directories
	
	string tester_root;
	
	// The filename of an existing test case to use as a base
	
	string use_test_case;
	
	// The SHA256 hash of an existing test case. If this is specified,
	// AlertTester will look in the hash repo or network to find the
	// test case and data.
	
	string use_test_case_hash;
	
	// The filename of a new test case to build from the input parameters
	// below. This is optional - AlertTester logs every test run by default,
	// and generates test case names based on the timestamp.
	
	string create_test_case;
	
	// Input parameters for creating a test case. If use_test_case is specified,
	// they are all optional. Else, they are all required.
	
	CommandLineInputs inputs;
	
	// The version of VirtuAlert to be tested
	
	string virtu_alert_commit;
	
	// If compare_with is specified, treat it as the 'actual' output
	// and treat use_test_case and use_test_case_hash as the 'expected'
	// output. All other options are ignored. VirtuAlert is not executed.
	
	string compare_with;
	
	// Tells AlertTester which flags should be used to invoke VirtuAlert.
	// Right now only endless mode will use this, and I want to patch VirtuAlert
	// so it's not needed, eventually.
	
	string cli_version;
	
	// Used by endless mode to force a particular timestamp on the log files.
	
	string inject_timestamp;
	
	// Forwards VirtuAlert's console output through AlertTester's
	// console for debugging
	
	bool forward_alert_output;
	
	// Usage: "./AlertTester --endless"
	// AlertTester will pull test cases and VirtuAlert versions from the Git
	// server and run tests endlessly.
	// Formerly called "TesterDaemon".
	// All other options are ignored and tester_root is set to "tester-daemon"
	// on the SD card
	
	bool endless;
	
	// Instead of running VirtuAlert, generate synthetic curl and timing logs
	// from the numpad input. This allows you to manually create test cases.
	// 2020-01Jan-15 - There's a bug where it still runs VirtuAlert and then
	// overwrites the output
	
	bool make_events_from_numpad;
	
	CommandLineArgs ();
	string hash_repo () const;
};

}

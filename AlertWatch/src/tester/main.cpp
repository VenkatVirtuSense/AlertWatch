#include <QDateTime>
#include <QDebug>
#include <QDir>

#include <functional>
#include <iostream>
#include <stdint.h>
#include <string>
#include <utility>

#include "cxxopts.hpp"

#include "tester/config.h"
#include "tester/freeze.h"
#include "tester/endless.h"
#include "tester/tester.h"
#include "tester/xml-merge.h"

namespace AlertTester {

using namespace std;

// Contains stuff main.cpp cares about but nobody else does

struct CommandLineArgs2 {
	CommandLineArgs cli_args;
	
	// If freeze_test_case is specified, freeze that test case into the 
	// hash repo and exit. No other options are used.
	
	string freeze_test_case;
	
	// Show hashes and hash repo paths for a given test case,
	// by hash or nickname.
	// e.g. AlertTester --show-test-case "2020-03-13 04"
	
	string show_test_case;
	
	// Load a test case by hash or nickname, modify it with new inputs, and
	// freeze it as a new test case.
	// e.g. AlertTester --modify-test-case "2020-03-13 04" --local-settings new_local_settings.xml
	
	string modify_test_case;
	
	string converge_test_case;
	
	bool test_xml_merge;
};

int converge (
	const string & tester_root,
	const string & virtu_alert_commit,
	const string & test_case_hash_or_nick
);

void set_string_arg (const cxxopts::ParseResult & parsed_options, const string & name, string & field) {
	if (parsed_options.count (name)) {
		field = parsed_options [name].as <string> ();
	}
}

void set_string_arg_force (const cxxopts::ParseResult & parsed_options, const string & name, string & field) {
	field = parsed_options [name].as <string> ();
}

void set_bool_arg_force (const cxxopts::ParseResult & parsed_options, const string & name, bool & field) {
	field = parsed_options [name].as <bool> ();
}

string CommandLineArgs::hash_repo () const {
	return tester_root + "/hash-repo";
}

CommandLineArgs::CommandLineArgs ():
	forward_alert_output (false),
	endless (false),
	make_events_from_numpad (false)
{
	//
}

CommandLineArgs2 get_cli_args (const cxxopts::ParseResult & parsed_options) {
	CommandLineArgs2 cli_args_2;
	auto & cli_args = cli_args_2.cli_args;
	auto & inputs = cli_args.inputs;
	
	{
		const pair <string, string &> string_pairs [] = {
			{"use-test-case",      cli_args.use_test_case},
			{"use-test-case-hash", cli_args.use_test_case_hash},
			{"show-test-case", cli_args_2.show_test_case},
			{"modify-test-case", cli_args_2.modify_test_case},
			
			{"virtu-alert-commit", cli_args.virtu_alert_commit},
			
			{"oni",                inputs.oni},
			{"numpad",             inputs.numpad},
			{"dynamic-settings",   inputs.dynamic_settings},
			{"local-settings",     inputs.local_settings},
			
			{"create-test-case",   cli_args.create_test_case},
			
			{"freeze-test-case",   cli_args_2.freeze_test_case},
			{"converge-test-case", cli_args_2.converge_test_case},
			{"compare-with", cli_args.compare_with},
			{"cli-version", cli_args.cli_version},
		};
		
		for (const auto & pair: string_pairs) {
			set_string_arg (parsed_options, pair.first, pair.second);
		}
	}
	
	{
		const pair <string, bool &> bool_pairs [] = {
			{"forward-alert-output", cli_args.forward_alert_output},
			{"endless", cli_args.endless},
			{"test-xml-merge", cli_args_2.test_xml_merge},
		};
		
		for (const auto & pair: bool_pairs) {
			set_bool_arg_force (parsed_options, pair.first, pair.second);
		}
	}
	
	// These ones are separate because they have default values, or something.
	
	{
		const pair <string, string &> string_pairs [] = {
			{"tester-root",          cli_args.tester_root},
		};
		
		for (const auto & pair: string_pairs) {
			set_string_arg_force (parsed_options, pair.first, pair.second);
		}
	}
	
	return cli_args_2;
}
}

using namespace std;

int main (int argc, char * argv []) {
	cxxopts::Options options ("AlertTester", "VstAlert automatic testing");
	options.add_options ()
		("h,help", "Print help")
		
		("tester-root", "directory to use as root for hash repo and temp dirs", cxxopts::value <string> ()->default_value (AlertTester::default_tester_root ()))
		
		("use-test-case", ".json test case to run or use as base", cxxopts::value <string> ())
		("use-test-case-hash", "hash of .json test case to use", cxxopts::value <string> ())
		("show-test-case", "hash or nickname of test case to show", cxxopts::value <string> ())
		("modify-test-case", "hash or nickname of test case to modify and re-freeze", cxxopts::value <string> ())
		
		("virtu-alert-commit", "Git commit to build VirtuAlert from", cxxopts::value <string> ())
		
		("oni", ".oni depth video file", cxxopts::value <string>  ())
		("numpad", ".csv numpad input file", cxxopts::value <string> ())
		("dynamic-settings", "dynamicSettings.xml", cxxopts::value <string> ())
		("local-settings", "VsAlertSettings-local.xml", cxxopts::value <string> ())
		
		("create-test-case", ".json test case to create / overwrite", cxxopts::value <string> ())
		
		("freeze-test-case", ".json test run to freeze", cxxopts::value <string> ())
		("compare-with", ".json test run to compare to --use-test-case", cxxopts::value <string> ())
		("converge-test-case", "", cxxopts::value <string> ())
		
		// Doesn't work in endless mode. Many of the options don't.
		
		("forward-alert-output", "Forward VirtuAlert output to this terminal", cxxopts::value <bool> ()->default_value ("false")->implicit_value ("true"))
		
		("endless", "Run in endless test server mode (Implied if no other options are passed)", cxxopts::value <bool> ()->default_value ("false")->implicit_value ("true"))
		("make-events-from-numpad", "Skip VirtuAlert and create synthetic curl and timing logs", cxxopts::value <bool> ()->default_value ("false")->implicit_value ("true"))
		("test-xml-merge", "Test XML merging for local settings", cxxopts::value <bool> ()->default_value ("false")->implicit_value ("true"))
		
		("cli-version", "CLI version to use with VirtuAlert", cxxopts::value <string> ())
	;
	
	const auto parsed_options = options.parse (argc, argv);
	
	if (parsed_options.count ("help")) {
		cout << options.help () << endl;
		return 0;
	}
	
	const auto cli_args_2 = AlertTester::get_cli_args (parsed_options);
	const auto & cli_args = cli_args_2.cli_args;
	
	if (cli_args_2.test_xml_merge) {
		return AlertTester::test_xml_merge ();
	}
	
	if (! cli_args_2.show_test_case.empty ()) {
		return AlertTester::show_test_case (cli_args, cli_args_2.show_test_case);
	}
	
	if (! cli_args_2.modify_test_case.empty ()) {
		return AlertTester::modify_test_case (cli_args, cli_args_2.modify_test_case);
	}
	
	if (! cli_args_2.freeze_test_case.empty ()) {
		cerr << "Freezing " << cli_args_2.freeze_test_case << endl;
		return AlertTester::freeze (cli_args_2.freeze_test_case, cli_args.hash_repo ());
	}
	
	if (! cli_args_2.converge_test_case.empty ()) {
		return AlertTester::converge (
			cli_args.tester_root,
			cli_args.virtu_alert_commit,
			cli_args_2.converge_test_case
		);
	}
	
	const auto & inputs = cli_args.inputs;
	
	// Endless testing mode is implied normally. But if any argument is specified that
	// could be used for one-off testing, don't imply endless testing.
	
	const reference_wrapper <const string> one_off_args [] = {
		cli_args.use_test_case,
		cli_args.use_test_case_hash,
		cli_args.virtu_alert_commit,
		inputs.oni,
		inputs.numpad,
		inputs.dynamic_settings,
		inputs.local_settings,
		cli_args.create_test_case,
		cli_args.compare_with,
		cli_args.cli_version,
	};
	
	bool endless_implied = true;
	
	for (const string & s: one_off_args) {
		if (! s.empty ()) {
			endless_implied = false;
		}
	}
	
	if (cli_args.endless || endless_implied) {
		return AlertTester::endless_mode (cli_args);
	}
	else {
		const auto result = AlertTester::run_test_and_evaluate (cli_args, "");
		if (result.passed ()) {
			return 0;
		}
		else {
			cerr << result.failure_reason () << endl;
			return 1;
		}
	}
}

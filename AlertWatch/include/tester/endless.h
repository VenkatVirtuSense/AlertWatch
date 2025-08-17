#pragma once

#include <string>

#include <QString>
#include <QVector>

#include "prefix-result.h"

namespace AlertTester {

using namespace std;

struct CommandLineArgs;

struct Branch {
	QString commitish; // anything 'git rev-parse' can handle, such as branch name, tag name, commit hash
	QString nickname;
	string cli_version;
	
	// Optional settings - Over-rides the test case settings if present
	
	string local_settings;
};

struct TestCaseHash {
	QString hash;
	QString nickname;
};

struct EndlessConfig {
	QVector <TestCaseHash> cases;
	QVector <Branch> branches;
	
	// needle: Hash prefix or nickname prefix
	
	PrefixResult get_case_fn (const string & hash_repo_root, const QString needle) const;
};

EndlessConfig load_endless_config (const QString & filename);
int endless_mode (const CommandLineArgs & cli_args);

}

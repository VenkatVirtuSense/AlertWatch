#pragma once

#include <QString>
#include <QStringList>

#include <string>

#include "updater_state_machine.h"

namespace Updater {

using namespace std;

// The following run_updater functions get the input from watchdog and initialize the updater object:
// 1. The original updater, further calls Updater::run() to do the actual update process.
//    Currently not in use, and is not covered by any test.
int run_updater (QStringList args);
// 2. The updater further calls Updater::run_2() that uses a state machine to do the actual update process.
//    Currently in use, and is covered by unit tests.
int run_updater_2 (QStringList args);
// 2. The updater for USB updater, also calls Updater::run_2()
//    Currently in use, and is covered by unit tests.
int run_updater_usb (QStringList args);

int run_delta_downloader (QStringList args);

bool expect_file_sha512 (QString path, QString sha512_hex);

// Sorry for re-inventing the wheel a bit
enum class LogLevel {
	Trace = 0,
	Debug,
	Warn,
	Info,
	Error,
};

struct ConsoleLogger {
	LogLevel log_level = LogLevel::Info;
	
	ConsoleLogger ();
	void log (LogLevel msg_level, const string & msg) const;
	void trace (const string & msg) const;
	void debug (const string & msg) const;
	void warn (const string & msg) const;
	void info (const string & msg) const;
	void error (const string & msg) const;
};

}

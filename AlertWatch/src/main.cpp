#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QProcess>

#include <iostream>
#include <stdint.h>
#include <string>
#include <vector>

#include <signal.h>
#include <unistd.h>

#include "Tracy.hpp"

#include "launch-options.h"
#include "logger.h"
#include "single_instance_lock.h"
#include "utils.h"
#include "watchdog-config.h"
#include "watchdog.h"

bool isServiceRunning(const std::string& serviceName) {
    std::string command = "systemctl is-active --quiet " + serviceName;
    int result = system(command.c_str());
    return result == 0; // system() returns 0 if the command was successful
}

using namespace std;

void signal_handler (int sig) {
	QCoreApplication::quit ();
}

LaunchOptions::LaunchOptions ():
	crash_recovery (false),
	just_crashed (false)
{}

LaunchOptions parse_launch_options (const QStringList & args) {
	LaunchOptions launch_options;
	
	// TODO: Some day come back and make this better
	
	const int argc = args.size ();
	
	for (int i = 1; i < argc; i++) {
		const auto & arg = args [i];
		
		if (arg == "--crash-recovery") {
			// We are launching from bootup.bash, so enable automatic crash recovery
			// This isn't used anymore, but it lets us detect whether we launched automatically
			// or manually. Unless the user manually automatically launches us.
			qDebug() << "Enabling crash recovery";
			launch_options.crash_recovery = true;
		}
		else if (arg == "--just-crashed") {
			launch_options.just_crashed = true;
		}
	}
	
	return launch_options;
}

int run_alertwatch (const QCoreApplication & a, const QStringList & args) {
	const LaunchOptions launch_options = parse_launch_options (args);
	
	Logger l ("AlertWatch.log");
	l.write_line ("");
	l.write_line ("Compiled for '" + string (Platform::name ()) + "'");
	l.write_line (get_build_id (args [0]));
	
	const string config_local_fn ("watchdog-config-local.json");
	
	// AlertWatch cannot start without a local config file
	// It would not know its serial number
	
	if (! QFile::exists (QString::fromUtf8 (QByteArray::fromStdString (config_local_fn)))) {
		l.write_line ("Entering configuration mode.");
		qDebug() << "Entering configuration mode.";
		reconfigure ();
		if (QProcess::startDetached (QString ("installed-version/AlertWatch/flip-and-relaunch.bash ") + Watchdog::get_actual_alert_version_name ())) {
			qDebug() << "Relaunching with new config";
		}
		else {
			qDebug() << "Error while relaunching";
		}
		return 0;
	}

	auto initial_config = load_initial_config(&l);
	if (! initial_config) {
		return 1;
	}
	auto iconfig = std::move (*initial_config);

	auto config_opt = load_config (&l, iconfig);
	if (! config_opt) {
		return 1;
	}
	auto config = std::move (*config_opt);
	
	if (! QFile::exists (config.cacert_path)) {
		cerr << "Can't find cacert.pem" << endl;
		return 1;
	}
	
	l.write_line (get_build_id (config.vst_alert_exe));
	
	const auto lock = FileLock::create (l, "AlertWatch.lock");
	if (! lock.has_value ()) {
		cerr << "KZ2HLLOA Can't open and lock AlertWatch.lock: Is another instance of AlertWatch running?" << endl;
		l.write_line ("KZ2HLLOA Exiting, can't lock AlertWatch.lock.");
		return 1;
	}
	
	CurlGuard cg;
	
	Watchdog wd (launch_options, config, iconfig, l);
	
	//l.write_line ("Running AlertWatch");		
	
	const auto rc = a.exec ();
	
	TracyMessageL ("Exited main loop gracefully");
	
	return rc;
}

int curl_version_test ();

int main (int argc, char *argv[]) {
	if (curl_version_test () != 0) {
		return 1;
	}
	
	QCoreApplication a (argc, argv);
	const auto args = QCoreApplication::arguments ();
	
	if (argc >= 2 && ! args [1].startsWith ("--")) {
		return run_utility_command (args);
	}

    std::string serviceName = "greengrass"; // Example: Check if Apache2 service is running
	std::string greengrassPath = "/home/vst/VirtuSense/VirtuAlert/installed-version/NUC-AWSGreenGrass-Fleet-Setup/";
	std::string greengrassInstallScript = "aws-fleet.py";
    bool needInstall = !isServiceRunning(serviceName) && std::filesystem::exists(greengrassPath + greengrassInstallScript);
	if (needInstall) {
		pid_t pid = fork();
		if (pid == -1) {
			std::cout << "Failed to fork." << std::endl;
			return 1;
		}
		if (pid == 0) {
			std::cout << "Start installing Greengrass..." << std::endl;
			if (chdir(greengrassPath.c_str()) != 0) {
				std::cout << "Failed to change directory to " << greengrassPath << std::endl;
				return 1;
			}
			std::string command = "sudo python3 " + greengrassInstallScript;
			system(command.c_str());
			std::cout << "Greengrass installation completed." << std::endl;
			exit(0);
		} 
    } else {
		std::cout << serviceName << " is running, or greengrass installion package doesn't exist." << std::endl;
    }
	
	signal (SIGINT, signal_handler);
	signal (SIGTERM, signal_handler);
	
	const auto rc = run_alertwatch (a, args);
	TracyMessageL ("Exited `main` gracefully");
	return rc;
}

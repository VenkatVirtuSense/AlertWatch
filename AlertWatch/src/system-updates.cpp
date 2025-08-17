#include "system-updates.h"

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include <QFile>
#include <QProcess>

#include <fcntl.h>
#include <sys/stat.h>

#include "network.h"
#include "platform.h"
#include "utils.h"
#include "watchdog-config.h"

namespace SystemUpdates {
	using namespace std;
	using std::chrono::milliseconds;
	using std::this_thread::sleep_for;
	
	Status has_passwordless_sudo () {
		const auto rc_sudo = QProcess::execute ("sudo", QStringList {
			"-n",
			"echo",
		});
		
		if (rc_sudo == 0) {
			return Status::Installed;
		}
		else {
			return Status::NotInstalled;
		}
	}
	
	struct UsbDevices {
		bool embrava_light = false;
	};
	
	/// Copies a file
	/// - With sudo powers
	/// - Forcibly over-writing the destination
	/// - Using a rename to protect against partial writes
	/// - Then checking if the destination file exists
	/// - does NOT call fsync
	
	Status sudo_copy (
		const Logger & logger,
		const QString & path_src,
		const QString & path_dst
	) {
		const QString path_tmp = path_dst + ".CMEFNZUO.temp";
		
		auto rc = QProcess::execute ("sudo", QStringList {
			"cp",
			"--force",
			path_src,
			path_tmp,
		});
		
		if (rc != 0) {
			logger.write_line ("NFSJ2KFT WARN: `sudo cp` failed");
			return Status::Error;
		}
		
		rc = QProcess::execute ("sudo", QStringList {
			"mv",
			"--force",
			path_tmp,
			path_dst,
		});
		
		if (rc != 0) {
			logger.write_line ("IPAMILDA WARN: `sudo mv` failed");
			return Status::Error;
		}
		
		if (! QFile::exists (path_dst)) {
			logger.write_line ("HHYCMKCA WARN: File didn't exist even though we just copied it");
			return Status::Error;
		}
		
		return Status::Installed;
	}
	
	/// Sets up udev rules for all the USB hardware the NUCs can use like
	/// Embrava lights, serial port adapters for TV, hardware watchdog, etc.
	
	Status install_udev_rules_nuc_2 (
		const Logger & logger, 
		const PersistentMetrics::StartReason start_reason
	) {
		const QString udev_rules_path_src ("installed-version/AlertWatch/100-nuc.rules");
		const QString udev_rules_path ("/etc/udev/rules.d/99-vstalert-nuc.rules");
		
		if (sudo_copy (logger, udev_rules_path_src, udev_rules_path) != Status::Installed)
		{
			logger.write_line ("3XPFAPVC WARN: Failed to install udev rules");
			return Status::Error;
		}
		
		logger.write_line ("3CTGS3AK INFO: Installed udev rules for NUC");
		
		auto rc = QProcess::execute ("sudo", QStringList {
			"udevadm",
			"control",
			"--reload-rules",
		});
		
		if (rc != 0) {
			logger.write_line ("FMV56IV3 WARN: Couldn't install udev rules for NUC");
			return Status::NotInstalled;
		}
		
		if (start_reason != PersistentMetrics::StartReason::PowerOn) {
			// Skip to check notification light connection, 
			// and directly run the trigger command since there are also other devices depend on udev-rules
			logger.write_line ("OHO5VZJ2 INFO: running udevadm trigger to fix permissions");
			rc = QProcess::execute ("sudo", QStringList {
				"udevadm",
				"trigger",
			});
			if (rc != 0) {
				logger.write_line ("7HHY4RZY WARN: Couldn't install udev rules for NUC");
				return Status::NotInstalled;
			}
		}
		
		return Status::Installed;
	}
	
	
	
	Status fix_ownership (
		const Logger & logger,
		const char * path,
		uint32_t expected_owner
	) {
		struct stat statbuf;
		auto rc = stat (path, &statbuf);
		if (rc != 0) {
			logger.write_line ("7M6RTAAO WARN: Can't stat path");
			return Status::NotInstalled;
		}
		
		if (statbuf.st_uid == expected_owner && statbuf.st_gid == expected_owner) {
			// Already has the correct owner and group
			return Status::Installed;
		}
		
		const auto rc_sudo = QProcess::execute ("sudo", QStringList {
			"-n",
			"chown",
			QString::number (expected_owner) + ":" + QString::number (expected_owner),
			path,
		});
		
		if (rc_sudo != 0) {
			logger.write_line ("FM363WRB WARN: Can't fix ownership of path");
			return Status::NotInstalled;
		}
		
		logger.write_line ("3CI3YBX3 INFO: Fixed ownership of path");
		
		return Status::Installed;
	}
	
	/// Fixes some NUC 11i5 systems not connecting to Ethernet.
	/// This is a known bug in our system image, AW patches around it:
	/// https://wiki.vst.best/en/tech/technical-requirement-docs/sprint-051/aw-patch-netplan
	
	Status install_netplan_patch (
		const Logger & logger
	) {
		if (sudo_copy (logger, "installed-version/AlertWatch/00-installer-config.yaml", "/etc/netplan/00-installer-config.yaml") != Status::Installed)
		{
			logger.write_line ("WTKEICZE WARN: Failed to install netplan patch");
			return Status::Error;
		}
		
		const auto rc = QProcess::execute ("sudo", QStringList {
			"-n",
			"netplan",
			"apply",
		});
		
		if (rc != 0)
		{
			logger.write_line ("MH7DDKIT WARN: Failed to call `netplan apply`");
			return Status::NotInstalled;
		}
		
		logger.write_line ("G37KXWLB INFO: Patched netplan file");
		
		return Status::Installed;
	}
	
	Status install (
		const Logger & logger, 
		const WatchdogConfig & cfg,
		const PersistentMetrics::StartReason start_reason,
		const string cpu_type
	) {
		const auto platform = Platform::get ();

		// As the following install commands are mostly independent to each other, 
		// this variable is used to prevent early-return, and make sure other commands can safely run if any one of them fails.
		Status install_status = Status::Installed;
		
		if (platform == Platform::Platform::Nuc) {
			if (install_udev_rules_nuc_2 (logger, start_reason) != Status::Installed) {
				install_status = Status::NotInstalled;
			}
			
			// Needed for HDMI-CEC
			auto rc = QProcess::execute ("sudo", QStringList {
				"-n",
				"adduser",
				qgetenv ("USER"),
				"dialout",
			});
			
			if (rc != 0) {
				logger.write_line ("ZG53VPYQ WARN: Couldn't add user to group `dialout`");
				install_status = Status::NotInstalled;
			}
			
			const Network::AllInterfacesInfo network_ifaces;
			
			rc = QProcess::execute ("sudo", QStringList {
				"-n",
				"iwconfig",
				QString::fromUtf8 (QByteArray::fromStdString (network_ifaces.wifi_name)),
				"power",
				"off",
			});
			
			if (rc != 0) {
				logger.write_line ("FI6L3DJC WARN: Couldn't disable powersaving on Wi-Fi");
				install_status = Status::NotInstalled;
			}
			
			if (cpu_type.find("NUC13") == string::npos && start_reason != PersistentMetrics::StartReason::Manual)
			{
				
				if (install_netplan_patch (logger) != Status::Installed)
				{
					logger.write_line ("43C6Q5MJ WARN: Couldn't patch /etc/netplan/ file.");
					install_status = Status::NotInstalled;
				}
			}

			// Held snap auto-refresh of all snaps indefinitely (manual refresh is still available)
			rc = QProcess::execute ("sudo", QStringList {
				"snap",
				"refresh",
				"--hold",
			});

			if (rc != 0) {
				logger.write_line ("4DOVUS4W WARN: Couldn't disable snap Chromium auto update");
				install_status = Status::NotInstalled;
			}

			// Install smartctl
			rc = QProcess::execute("sudo", QStringList{"apt", "install", "smartmontools"});
			if (rc != 0) {
				logger.write_line ("53BIJ2SH WARN: Couldn't install smartmontools");
				install_status = Status::NotInstalled;
			}
		}
		else if (platform == Platform::Platform::Persee) {
			fix_ownership (logger, "/media/ubuntu/VST_SD", 1000);
			fix_ownership (logger, "/etc", 0);
		}
		else if (platform == Platform::Platform::PerseePlus) {
			// Nothing for Persee Plus yet
		}
		
		return install_status;
	}
}

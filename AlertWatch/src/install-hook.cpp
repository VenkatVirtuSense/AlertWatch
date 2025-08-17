#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStringList>

#include "platform.h"
#include "updater.h"

namespace InstallHook {
	struct Installer {
		QFile f;
		
		Installer ():
			f ("VST_SD/alert_watch_logs/install-hook.txt")
		{
			
		}
		/*
		int ensure_openvino4 () {
			const QString tarball ("2022-01Jan-14-e5df8020.tar");
			const QString sha512 ("e5df80209c82b681ef347d50f3d12b8aeaf23ac8310ee63b14633c64ba2bc851feb412555cb4fe8e2be17593bdd7834d05b5b01634462116d19936f7f7a99b3d");
			
			// If OpenVINO 2021.4.x appears to be installed, skip the entire process
			
			if (QFile::exists ("/opt/intel/openvino_2021.4.582/opencv/version.txt")) {
				f.write ("OpenVINO 2021.4.582 appears to be installed.\n");
				return 0;
			}
			
			{
				QDir d;
				if (! d.mkpath ("alert_watch_persistent/one-offs")) {
					f.write ("Can't mkpath `alert_watch_persistent/one-offs\n");
					return 1;
				}
				if (! d.mkpath ("alert_watch_persistent/temp-7ZMMDUOE")) {
					f.write ("Can't mkpath `alert_watch_persistent/temp-7ZMMDUOE\n");
					return 1;
				}
			}
			
			Updater::ConsoleLogger logger;
			Updater::Updater u {
				"https://vstalert-update.com/alert-updates",
				"user:ivy spill flask dent scoff dill dove panda taunt wilt",
				logger,
			};
			
			bool downloaded = false;
			
			const QString dest_path = "alert_watch_persistent/one-offs/" + tarball;
			
			// There is a known issue with the updater where if the file
			// is already downloaded, the server will respond with
			// 416 Range Not Satisfiable, because we can't ask for a 0-byte
			// range. It's a stupid, preventable one-off error caused by the HTTP spec.
			// To get around this, we check the SHA512 first. If it passes,
			// skip all the HTTP stuff. If it fails, download and hash as normal.
			
			if (! Updater::expect_file_sha512 (dest_path, sha512)) {
				// Try multiple times to complete the download
				for (uint32_t i = 0; i < 5; i++) {
					if (0 == u.download ("one-offs/" + tarball, dest_path)) 
					{
						downloaded = true;
						break;
					}
					f.write ("Retrying download...\n");
				}
				
				if (! downloaded) {
					f.write (("Can't download `" + tarball + "`\n").toUtf8 ());
					return 1;
				}
				
				if (! Updater::expect_file_sha512 (dest_path, sha512)) {
					f.write (("Can't verify hash of `" + tarball + "`, deleting it...\n").toUtf8 ());
					QFile::remove (dest_path);
					return 1;
				}
			}
			
			if (0 != QProcess::execute ("tar", {
				
			})) {
				
			}
			
			return 1;
		}
		*/
		int run (const QStringList & args) {
			f.open (QFile::Append);
			if (! f.isOpen ()) {
				return 1;
			}
			
			f.write ("And C++ was here\n");
			f.write ("I am a descendant of 60943eeba but am not 60943eeba itself\n");
			f.write ("Args:\n");
			for (const auto arg: args) {
				f.write (arg.toUtf8 ());
				f.write ("\n");
			}
			
			if (Platform::get () == Platform::Platform::Nuc) {
				/*
				if (0 != ensure_openvino4 ()) {
					f.write ("Failed to install OpenVINO 2021.4.x\n");
					return 1;
				}
				*/
			}
			
			return 0;
		}
	};
	
	int run (const QStringList & args) {
		Installer i;
		return i.run (args);
	}
}

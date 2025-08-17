#include "updater.h"

#include <atomic>
#include <chrono>
#include <iostream>
#include <optional>
#include <stdint.h>
#include <string>
#include <unistd.h>
#include <vector>

#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

#include <signal.h>

#include "curl/curl.h"
#include "json.hpp"

#include "utils.h"

namespace Updater {

using namespace std;
using namespace chrono;
using json = nlohmann::json;

atomic_bool quit_flag = false;

void signal_handler (int sig) {
	quit_flag.store (true);
}

/// Rename, destroying the destination file / directory if needed.
/// the Qt rename function doesn't do this.
/// Returns 0 on success.

int rename (QString src, QString dst) {
	const auto src_s = src.toUtf8 ().toStdString ();
	const auto dst_s = dst.toUtf8 ().toStdString ();
	
	return ::rename (src_s.c_str (), dst_s.c_str ());
}

bool expect_file_sha512 (const QString path, const QString sha512_hex) {
	QFile f (path);
	f.open (QFile::ReadOnly);
	if (! f.isOpen ()) {
		return false;
	}
	
	QCryptographicHash hasher (QCryptographicHash::Sha512);
	hasher.addData (&f);
	
	return sha512_hex == hasher.result ().toHex ();
}

ConsoleLogger::ConsoleLogger () {
	const auto log_level_c = getenv ("LOG_LEVEL");
	if (log_level_c == nullptr) {
		return;
	}
	const string log_level_s (log_level_c);
	if (log_level_s == "trace") {
		log_level = LogLevel::Trace;
	}
	else if (log_level_s == "debug") {
		log_level = LogLevel::Trace;
	}
	else if (log_level_s == "warn") {
		log_level = LogLevel::Trace;
	}
	else if (log_level_s == "info") {
		log_level = LogLevel::Trace;
	}
	else if (log_level_s == "error") {
		log_level = LogLevel::Trace;
	}
}

void ConsoleLogger::log (LogLevel msg_level, const string & msg) const {
	if (msg_level < log_level) {
		return;
	}
	
	cerr << msg << endl;
}

void ConsoleLogger::trace (const string & msg) const {
	log (LogLevel::Trace, msg);
}

void ConsoleLogger::debug (const string & msg) const {
	log (LogLevel::Debug, msg);
}

void ConsoleLogger::warn (const string & msg) const {
	log (LogLevel::Warn, msg);
}

void ConsoleLogger::info (const string & msg) const {
	log (LogLevel::Info, msg);
}

void ConsoleLogger::error (const string & msg) const {
	log (LogLevel::Error, msg);
}

struct Updater {
	QString repo_path;
	QString creds;
	const ConsoleLogger & logger;
	QString version_name;
	QString keyring_file;
	QString throttle;
	
	string status = "";
	int64_t bytes_per_second = 0;
	int64_t bytes_downloaded = 0;
	
	void write_heartbeat ();
	void write_heartbeat (string);
	int download (QString source_url, QString dest_path);
	
	bool version_is_installed () const;
	
	QString get_temp_unpack_dir (const QString & version_name);
	int unpack (const QString & version_name, const QString & tarball_path);
	int commit (const QString & version_name);
	
	int run (const QString &, const bool &);
	int run_2 (const QString &, const bool &);
};

void Updater::write_heartbeat () {
	cout << status << ", " << bytes_downloaded << endl;
	
	const json j {
		{"status", status},
		{"bytes_per_second", bytes_per_second},
		{"bytes_downloaded", bytes_downloaded},
	};
	
	const auto msg = json::to_msgpack (j);
	
	const QString path ("/run/virtualert/updater-GM577H5N.msgpack");
	
	QFile f (path + ".temp");
	f.open (QFile::WriteOnly);
	
	f.write ((const char *)msg.data (), msg.size ());
	
	f.close ();
	
	const auto path_s = path.toUtf8 ().toStdString ();
	const auto path_temp_s = path_s + ".temp";
	
	rename (path_temp_s.c_str (), path_s.c_str ());
}

void Updater::write_heartbeat (string new_status) {
	status = std::move (new_status);
	write_heartbeat ();
}

int Updater::download (QString source_url, QString dest_path) {
	const auto start_instant = steady_clock::now ();
	// int64_t last_bytes_downloaded = 0;
	// int64_t last_dur_ms = 0;
	
	const auto continue_at = get_file_size (dest_path.toUtf8 ().toStdString ()).value_or (0);
	
	logger.trace ("Resuming download at " + to_string (continue_at));
	
	const auto initial_file_size = QFileInfo (dest_path).size ();
	
	QProcess p;
	p.start (Platform::curl_name (), {
		"--continue-at",
		QString::number (continue_at),
		"--cacert",
		"installed-version/AlertWatch/cacert.pem",
		"--fail",
		"-u",
		creds,
		"-o",
		dest_path,
		"--limit-rate",
		throttle,
		repo_path + "/" + source_url,
	});
	if (! p.waitForStarted (10000)) {
		logger.error ("Couldn't start curl, this is very bad");
		return 1;
	}
	p.closeReadChannel (QProcess::StandardError);
	p.closeReadChannel (QProcess::StandardOutput);
	
	bytes_downloaded = 0;
	bytes_per_second = 0;
	
	while (true) {
		const auto now = steady_clock::now ();
		const auto dur_ms = duration_cast <milliseconds> (now - start_instant).count ();
		
		QFileInfo fi (dest_path);
		bytes_downloaded = fi.size ();
		if (dur_ms >= 1000) {
			bytes_per_second = 1000 * (bytes_downloaded - initial_file_size) / (dur_ms);
		}
		
		// cerr << "B/s " << bytes_per_second << endl;
		// cerr << "Got " << bytes_downloaded << " bytes" << endl;
		
		// last_bytes_downloaded = bytes_downloaded;
		// last_dur_ms = dur_ms;
		
		write_heartbeat ();
		
		if (p.waitForFinished (500)) {
			break;
		}
		
		if (quit_flag.load ()) {
			logger.debug ("Caught signal, cancelling download");
			p.kill ();
			return 1;
		}
	}
	
	logger.debug ("Curl exited with " + to_string (p.exitCode ()));
		
	return p.exitCode ();
}

QString Updater::get_temp_unpack_dir (const QString & version_name) {
	return "versions/" + version_name + ".partial";
}

int Updater::unpack (
	const QString & version_name,
	const QString & tarball_path
) {
	const auto temp_unpack_dir = get_temp_unpack_dir (version_name);
	
	// I don't fully understand this part so I'm just replicating it as-is
	// I think it's the precursor to del-version.bash
	
	if (0 != QProcess::execute ("touch", {temp_unpack_dir})) {
		return 1;
	}
	if (0 != QProcess::execute ("chmod", {"-R", "u+w", temp_unpack_dir})) {
		return 1;
	}
	if (0 != QProcess::execute ("rm", {"-rf", temp_unpack_dir})) {
		return 1;
	}
	{
		QDir d;
		if (! d.mkpath (temp_unpack_dir)) {
			return 1;
		}
	}
	
	write_heartbeat ("unpacking");
	
	if (0 != QProcess::execute ("tar", {
		"-C",
		temp_unpack_dir,
		"--delay-directory-restore",
		"--ignore-zeros",
		"-xf",
		tarball_path,
	})) {
		return 1;
	}
	
	// Make sure all the unpacking is flushed to disk before we do other stuff
	sync ();
	
	write_heartbeat ("installing");
	
	const QString install_hook = temp_unpack_dir + "/versions/" + version_name + "/AlertWatch/install-hook.bash";
	
	if (false && QFile::exists (install_hook)) {
		qDebug () << "Running install hook" << install_hook;
		if (0 != QProcess::execute (install_hook, {
			version_name,
		})) {
			// Install hook failed
			return 1;
		}
	}
	else {
		// No install hook, skip installing
		qDebug () << "No install hook, skipping";
	}
	
	// Make sure anything the install hook did is flushed to disk
	sync ();
	
	return 0;
}

int Updater::commit (const QString & version_name) {
	const auto temp_unpack_dir = get_temp_unpack_dir (version_name);
	
	if (0 != QProcess::execute ("chmod", {
		"u+w",
		temp_unpack_dir + "/versions",
	})) {
		logger.error ("Failed to mark the temp versions dir read-write");
		return 1;
	}
	
	if (0 != QProcess::execute ("chmod", {
		"u+w",
		temp_unpack_dir + "/versions/" + version_name,
	})) {
		logger.error ("Failed to mark the directory read-write");
		return 1;
	}
	
	// Move it into place. Everything hinges on this.
	sync ();
	
	if (0 != rename (temp_unpack_dir + "/versions/" + version_name, "versions/" + version_name)) {
		logger.error ("atomic rename commit failed");
		return 1;
	}
	
	// This is optional but very nice to have
	
	if (0 != QProcess::execute ("chmod", {
		"u-w",
		"versions/" + version_name,
	})) {
		logger.error ("Failed to mark the directory read-only");
		return 1;
	}
	
	// Tear down the temp unpack dir
	
	{
		QDir d;
		if (! d.rmdir (temp_unpack_dir + "/versions")) {
			logger.error ("removing temp_unpack_dir failed");
			return 1;
		}
		if (! d.rmdir (temp_unpack_dir)) {
			logger.error ("removing temp_unpack_dir failed");
			return 1;
		}
	}
	
	// Do a sync after the rename, too.
	sync ();
	
	return 0;
}

bool Updater::version_is_installed () const {
	QDir d ("versions/" + version_name);
	return d.exists ();
}

int Updater::run (const QString & tarball_name, const bool & from_usb_updater) {
	const auto download_dest = "version-tarballs/" + tarball_name;
	const auto download_dest_temp = download_dest + ".partial";
	
	for (uint32_t i = 0; i < 10; i += 1) {
		logger.trace ("Checking whether version is already installed...");
		
		if (version_is_installed ()) {
			logger.info ("Version looks installed, exiting");
			return 0;
		}
		
		if (QFile::exists (download_dest)) {
			if (0 != unpack (version_name, download_dest)) {
				logger.error ("unpack failed");
				return 1;
			}
			if (0 != commit (version_name)) {
				logger.error ("commit failed");
				return 1;
			}
			
			continue;
		}
		
		// Download
		
		QDir dir;
		if (! dir.mkpath ("version-tarballs")) {
			logger.error ("Couldn't mkpath version-tarballs");
			return 1;
		}
		
		// Always re-download the sig, cause otherwise we can easily get a 416 Range Unsatisfiable
		// I'm pretty sure I got the server right according to spec. But the spec says a download of
		// 0 bytes is a 416. I think it's dumb. But, whatever.
		
		QFile::remove (download_dest_temp + ".sig");

		if (from_usb_updater) {
			// download from usb
			const auto source_dest = repo_path + "/version-tarballs/" + tarball_name;

			logger.debug ("Copying signature... from USB updater");
			if (!QFile::copy(source_dest + ".sig", download_dest_temp + ".sig")) {
				logger.error ("Failed to copy signature from USB-Updater");
				continue;
			}

			logger.debug ("Copying tarball... from USB updater");
			if (!QFile::copy(source_dest, download_dest_temp)) {
				logger.error ("Failed to copy package from USB-Updater");
				continue;
			}
		} else {
			// download from server
			logger.debug ("Downloading signature...");
			
			if (0 != download (tarball_name + ".sig", download_dest_temp + ".sig"))
			{
				logger.error ("Failed to download signature");
				continue;
			}
			
			write_heartbeat ("downloading_package");
			
			logger.debug ("Downloading tarball...");
			
			if (quit_flag.load ()) {
				logger.debug ("Caught signal, stopping updater");
				return 1;
			}
			
			const auto curl_code = download (tarball_name, download_dest_temp);
			if (curl_code != 0 && curl_code != 22)
			{
				logger.error ("Error while downloading package, other than HTTP error, giving up...");
				continue;
			}
			if (curl_code == 22) {
				logger.debug ("Curl code 22, download might be corrupt, deleting and restarting...");
				QFile::remove (download_dest_temp);
				continue;
			}
			
			cerr << "Curl: " << (int64_t)curl_code << endl;
		}

		// Verifying Signature

		write_heartbeat ("verifying_signature");
		
		if (0 != verify_file (keyring_file, download_dest_temp)) {
			logger.error ("Failed to verify crypto signature.");
			continue;
		}

		// rename temp files

		QFile::remove ("version-tarballs/" + tarball_name);
		QFile::remove ("version-tarballs/" + tarball_name + ".sig");
		if (0 != rename (download_dest_temp, download_dest)) {
			logger.error ("Can't atomic-rename tarball");
			continue;
		}
		if (0 != rename (download_dest_temp + ".sig", download_dest + ".sig")) {
			logger.error ("Can't atomic-rename signature file");
			continue;
		}
	}
	
	return 0;
}

int Updater::run_2 (const QString & tarball_name, const bool & from_usb_updater) {
	const auto download_dest = "version-tarballs/" + tarball_name;
	const auto download_dest_temp = download_dest + ".partial";

	QDir dir;
	if (! dir.mkpath ("version-tarballs")) {
		logger.error ("Couldn't mkpath version-tarballs");
		return 1;
	}

	if (quit_flag.load ()) {
		logger.debug ("Caught signal, stopping updater");
		return 1;
	}

	auto curr_state = InnerUpdaterDecision::UpdaterState::CheckAlreadyInstalled;

	for (uint32_t i = 0; i < 10; i++) {
		InnerUpdaterDecision::Input input;

		switch (curr_state) {
			case InnerUpdaterDecision::UpdaterState::Exit:
				if (input.installed) {
					logger.info ("Version looks installed, exiting");
					return 0;
				} else {
					return 1;
				}
				break;
			case InnerUpdaterDecision::UpdaterState::CheckAlreadyInstalled:
				logger.trace ("Checking whether version is already installed...");
				if (version_is_installed ()) {
					input.installed = true;
					break;
				}
				input.installed = false;
				break;
			case InnerUpdaterDecision::UpdaterState::CheckTarballExist:
				input.tarball_exist = QFile::exists(download_dest);
				break;
			case InnerUpdaterDecision::UpdaterState::TryUnpackAndCommit:
				if (0 != unpack (version_name, download_dest)) {
					logger.error ("unpack failed");
					input.unpacked_and_commited = false;
					break;
				}
				if (0 != commit (version_name)) {
					logger.error ("commit failed");
					input.unpacked_and_commited = false;
					break;
				}
				input.unpacked_and_commited = true;
				break;
			case InnerUpdaterDecision::UpdaterState::Download:
				// Always re-download the sig, cause otherwise we can easily get a 416 Range Unsatisfiable
				// I'm pretty sure I got the server right according to spec. But the spec says a download of
				// 0 bytes is a 416. I think it's dumb. But, whatever.
				
				QFile::remove (download_dest_temp + ".sig");
				QFile::remove (download_dest_temp);

				if (from_usb_updater) {
					// download from usb
					const auto source_dest = repo_path + "/alert-updates/" + tarball_name;

					logger.debug ("Copying signature... from USB updater");
					if (!QFile::copy(source_dest + ".sig", download_dest_temp + ".sig")) {
						logger.error ("Failed to copy signature from USB-Updater");
						input.downloaded = false;
						break;
					}

					logger.debug ("Copying tarball... from USB updater");
					if (!QFile::copy(source_dest, download_dest_temp)) {
						logger.error ("Failed to copy package from USB-Updater");
						input.downloaded = false;
						break;
					}
				} else {
					// download from server
					logger.debug ("Downloading signature...");
					
					if (0 != download (tarball_name + ".sig", download_dest_temp + ".sig"))
					{
						logger.error ("Failed to download signature");
						input.downloaded = false;
						break;
					}
					
					write_heartbeat ("downloading_package");
					
					logger.debug ("Downloading tarball...");

					const auto curl_code = download (tarball_name, download_dest_temp);
					if (curl_code != 0 && curl_code != 22)
					{
						logger.error ("Error while downloading package, other than HTTP error, giving up...");
						input.downloaded = false;
						break;
					}
					if (curl_code == 22) {
						logger.debug ("Curl code 22, download might be corrupt, deleting and restarting...");
						QFile::remove (download_dest_temp);
						break;
					}
					
					cerr << "Curl: " << (int64_t)curl_code << endl;
				}
				input.downloaded = true;
				break;
			case InnerUpdaterDecision::UpdaterState::VerifySig:
				write_heartbeat ("verifying_signature");
				if (0 != verify_file (keyring_file, download_dest_temp)) {
					logger.error ("Failed to verify crypto signature.");
					input.verified = false;
					break;
				}
				input.verified = true;
				break;
			case InnerUpdaterDecision::UpdaterState::RenameDownloadedTemp:
				QFile::remove ("version-tarballs/" + tarball_name);
				QFile::remove ("version-tarballs/" + tarball_name + ".sig");

				if (0 != rename (download_dest_temp, download_dest)) {
					logger.error ("Can't atomic-rename tarball");
					input.renamed = false;
					break;
				}
				make_file_unexecutable("version-tarballs/" + tarball_name.toStdString());
				if (0 != rename (download_dest_temp + ".sig", download_dest + ".sig")) {
					logger.error ("Can't atomic-rename signature file");
					input.renamed = false;
					break;
				}
				make_file_unexecutable("version-tarballs/" + tarball_name.toStdString() + ".sig");

				input.renamed = true;
				break;
			default:
				break;
		}

		curr_state = InnerUpdaterDecision::decide(curr_state, input);
	}
	
	return 0;
}

int run_updater (QStringList args) {
	signal (SIGINT, signal_handler);
	signal (SIGTERM, signal_handler);
	
	const ConsoleLogger logger;
	
	logger.trace ("Parsing CLI args...");
	
	if (args.size () < 6) {
		cerr << "Usage: ./AlertWatch updater <endpoint> <version_name> <creds> <keyring> <throttle>" << endl;
		
		return 1;
	}
	
	const auto & repo_url = args [2];
	const auto & version_name = args [3];
	const auto & creds = args [4];
	const auto & keyring_file = args [5];
	const auto & throttle = args [6];
	
	Updater updater {
		repo_url,
		creds,
		logger,
		version_name,
		keyring_file,
		throttle,
	};
	
	const auto tarball_name = "VirtuAlert-" + version_name + ".tar.gz";
	
	return updater.run (tarball_name, false);
}

int run_updater_2 (QStringList args) {
	signal (SIGINT, signal_handler);
	signal (SIGTERM, signal_handler);
	
	const ConsoleLogger logger;
	
	logger.trace ("Parsing CLI args...");
	
	if (args.size () < 8) {
		cerr << "Usage: ./AlertWatch updater_2 <endpoint> <version_name> <creds> <keyring> <throttle> <tarball_name>" << endl;
		
		return 1;
	}
	
	const auto & repo_url = args [2];
	const auto & version_name = args [3];
	const auto & creds = args [4];
	const auto & keyring_file = args [5];
	const auto & throttle = args [6];
	const auto & tarball_name = args [7];
	
	Updater updater {
		repo_url,
		creds,
		logger,
		version_name,
		keyring_file,
		throttle,
	};
	
	return updater.run_2 (tarball_name, false);
}

int run_updater_usb (QStringList args) {
	signal (SIGINT, signal_handler);
	signal (SIGTERM, signal_handler);
	
	const ConsoleLogger logger;
	
	logger.trace ("Parsing CLI args...");
	
	if (args.size () < 6) {
		cerr << "Usage: ./AlertWatch updater_usb <usb_repo_path> <version_name> <keyring> <tarball_name>" << endl;
		
		return 1;
	}
	
	const auto & repo_path = args [2];
	const auto & version_name = args [3];
	const auto & keyring_file = args [4];
	const auto & tarball_name = args [5];
	
	Updater updater {
		repo_path,
		"",
		logger,
		version_name,
		keyring_file,
		"",
	};
	
	return updater.run_2 (tarball_name, true);
}

struct Subpackage {
	string filename;
	int64_t length = 0;
	
	// BLAKE2b, current generic hash for libsodium
	vector <uint8_t> hash;
};

struct Package {
	vector <Subpackage> subpackages;
};

optional <Package> verify_signature_2021_03Mar_09 (const vector <uint8_t> & signature_msgpack) {
	const size_t max_sig_len = 1024 * 1024;
	if (signature_msgpack.size () > max_sig_len) {
		return nullopt;
	}
	
	json j;
	try {
		j = json::from_msgpack (signature_msgpack);
	}
	catch (const std::exception &) {
		return nullopt;
	}
	
	string version;
	vector <uint8_t> pubkey;
	vector <uint8_t> signature;
	
	try {
		version = static_cast<std::string> (j["version"]);
		if (version != "2021_03Mar_09") {
			return nullopt;
		}
		
		pubkey = j ["pubkey"].get_binary ();
		signature = j ["signature"].get_binary ();
	}
	catch (const std::exception &) {
		return nullopt;
	}
	
	return nullopt;
}

}

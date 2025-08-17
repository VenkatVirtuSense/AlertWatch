#include "utils.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDomDocument>
#include <QProcess>
#include <QThread>
#include <QRegularExpression>

#include <fstream>
#include <iostream>
#include <vector>

#include <sys/stat.h>

#include "curl/curl.h"
#include <sodium.h>

#include "json.hpp"

#include "auto_wifi.h"
#include "delta-downloader.h"
#include "dynamic-settings.h"
#include "heartbeat.h"
#include "io-thread.h"
#include "microphone.h"
#include "logger.h"
#include "state-machine.h"
#include "sub_commands/sub_commands.h"
#include "system_control/install_certs.h"
#include "updater_state_machine.h"
#include "updater.h"
#include "watchdog-config.h"
#include "wifi-config.h"
#include "health-check.h"
#include "hw_watchdog.h"
#include "database.h"
#include "singleton.h"

namespace ChromiumSubprocess {
	int test ();
}

namespace CloudConfig {
	int test ();
}

namespace InstallHook {
	int run (const QStringList & args);
}

int cloud_config_test ();
int sep_parse_test ();

namespace AutoReboot {
	namespace Tests {
		int reboot_condition_test ();
	}
}

namespace Network {
	int test ();
}

namespace PingServer {
	int run (const QStringList & args);
}

namespace Wifi {
	int test ();
}

using json = nlohmann::json;
using namespace std;

namespace Utils {
	optional<QString> get_lsusb (const QStringList & flag) {
		QProcess p;
		p.start ("lsusb", flag);
		if (! p.waitForFinished (5000)) {
			return nullopt;
		}
		return p.readAllStandardOutput();
	}

	DetectedCameras detect_cameras () {
		DetectedCameras output;
		
		const auto lsusb_output = get_lsusb ();
		if (! lsusb_output.has_value ()) {
			output.timed_out = true;
			return output;
		}

		const auto lines = lsusb_output.value ().split ('\n', QString::SkipEmptyParts);
		for (const auto & line : lines) {
			if (line.isEmpty ()) {
				break;
			}

			if (line.contains ("12d3:4322")) {
				output.ptz_usb = true;
			}
			if (line.contains ("067b:23a3")) {
				output.ptz_serial = true;
			}
			if (line.contains ("045e:097a")) {
				output.azure_kinect = true;
			}
			if (line.contains ("2bc5:0403")) {
				output.orbbec_astra = true;
			}
			if (line.contains ("2bc5:060f")) {
				output.orbbec_astra_pro_plus = true;
			}
			if(line.contains("2bc5:066b")) {
				output.femto_bolt = true;
			}
			if(line.contains("2bc5:0669")) {
				output.femto_mega = true;
			}
			if (line.contains ("045e:")) {
				output.lines.push_back (line.toStdString ());
			}
			else if (line.contains ("2bc5:")) {
				output.lines.push_back (line.toStdString ());
			}
		}
		
		return output;
	}

	optional<int> short_month_string_to_int (const QString & month) {
		if (month == "Jan") {
			return 1;
		} else if (month == "Feb") {
			return 2;
		} else if (month == "Mar") {
			return 3;
		} else if (month == "Apr") {
			return 4;
		} else if (month == "May") {
			return 5;
		} else if (month == "Jun") {
			return 6;
		} else if (month == "Jul") {
			return 7;
		} else if (month == "Aug") {
			return 8;
		} else if (month == "Sep") {
			return 9;
		} else if (month == "Oct") {
			return 10;
		} else if (month == "Nov") {
			return 11;
		} else if (month == "Dec") {
			return 12;
		}
		return nullopt;
	}

	// Last reboot time does not consider power cycles but only soft reboots
	optional<QDateTime> get_last_reboot_time () {
		QProcess p;
		p.start("last", QStringList{"reboot"});
		if (! p.waitForFinished(5*1000)) {
			p.kill();
			return nullopt;
		}

		QString line;
		auto const anchor_timestamp = QDateTime::currentDateTime();

		bool first_line = true;
		while(p.canReadLine()) {
			line = p.readLine();
			if (! line.startsWith("reboot")) {
				continue;
			}
			if (first_line) {
				first_line = false; // skip first line, e.g. "reboot   system boot  5.4.0-94-generic Thu Oct 26 19:58   still running"
				continue;
			}
			// e.g. "reboot   system boot  5.4.0-94-generic Thu Oct 26 17:35 - 19:57  (02:21)"
			const auto line_list = line.split(QRegularExpression("\\s+"));
			const auto month = short_month_string_to_int(line_list.at(5));
			const auto date = line_list.at(6).toInt();
			const auto time = line_list.at(7).split(":");
			const auto hour = time.at(0).toInt();
			const auto minute = time.at(1).toInt();
			const bool power_cycled = line_list.at(9).toStdString() == "running";
			const bool time_invalid = hour < 0 || hour > 23 || minute < 0 
								|| minute > 59 || (time.size() != 2);
			const bool date_invalid = date < 1 || date > 31;
			const bool month_invalid = !month.has_value();
			if (power_cycled || month_invalid || date_invalid || time_invalid) {
				continue;
			}
			QDateTime line_timestamp (QDate(anchor_timestamp.date().year(), 
										month.value(), date), 
										QTime(hour, minute, 0)
									);
			if (line_timestamp.isValid ()) {
				return line_timestamp;
			}
		}
		return nullopt;
	}

	std::string string_join(const std::vector<std::string> &str_list, const std::string delimiter) {
		if (!str_list.size()) {
			return "";
		}
		std::vector<char> result;
		for (int i = 0; i < str_list.size() - 1; i++) {
			for (auto c : str_list[i]) {
				result.push_back(c);
			}
			for (auto c : delimiter) {
				result.push_back(c);
			}
		}
		for (auto c : str_list[str_list.size() - 1]) {
			result.push_back(c);
		}
		return std::string{result.begin(), result.end()};
	}
}

string get_build_id (const QString & exeFilename) {
	QProcess readelf;
	readelf.start ("bash", QStringList {
		"-c",
		QString ("readelf -n ") + exeFilename + " | grep \"Build ID:\" | cut -b 5-",
	});
	
	if (readelf.waitForFinished (30000)) {
		return readelf.readAll ().trimmed ().toStdString ();
	}
	else {
		// QProcess will kill subprocesses for us 
		// when it goes out of scope and is destructed
		return "";
	}
}

QByteArray get_machine_id () {
	QFile machine_id_file ("/etc/machine-id");
	machine_id_file.open (QFile::ReadOnly);
	return machine_id_file.readAll ().trimmed ();
}

bool date_is_wrong (const WatchdogConfig & config) {
	const QString fmt ("yyyy-MM-dd");
	const QString dateString = QDate::currentDate ().toString (fmt);
	
	const bool wrong = dateString < config.minimum_date;
	if (wrong) {
		qDebug () << dateString;
	}
	
	return wrong;
}

void debug_xml_1 () {
	QDomDocument doc;
	{
		QFile defaultsFile ("dynamicSettings.xml");
		if (! defaultsFile.open (QFile::ReadOnly)) {
			qDebug() << "Can't open file";
			return;
		}
		
		if (! doc.setContent (&defaultsFile, false)) {
			qDebug() << "Can't parse file";
			return;
		}
	}
	
	const auto node_list_dynamic_settings = doc.elementsByTagName ("riskLevel");
	if (node_list_dynamic_settings.isEmpty ()) {
		qDebug() << "Can't find DynamicSettings node";
		return;
	}
	
	auto node_dynamic_settings = node_list_dynamic_settings.at (0);
	node_dynamic_settings.firstChild ().setNodeValue (":V");
	
	{
		QFile runDynamicSettingsFile ("/run/virtualert/dynamicSettings.xml");
		runDynamicSettingsFile.open (QFile::WriteOnly);
		
		qDebug () << doc.toString ();
		runDynamicSettingsFile.write (doc.toString ().toUtf8 ());
	}
}

void debug_xml_2 () {
	QDomDocument heartbeat_xml;
	if (heartbeat_xml.setContent (QString ("<heartbeat frames=\"390\" client_time=\"116738962\" time=\"2019-07-25 15:26:35\" serialNumber=\"00000020\" type=\"calibration\" pause_status=\"unknown_pause_status\" last_curl_code=\"0\" last_https_code=\"200\"/>"))) 
	{
		qDebug() << "Parsed.";
	}
	else {
		qDebug() << "Error.";
	}
	
	const auto attributes = heartbeat_xml.documentElement ().attributes ();
	
	qDebug() << "Attributes";
	
	for (int i = 0; i < attributes.count (); i++) {
		const auto attr = attributes.item (i).toAttr ();
		const auto name = attr.name ();
		const auto value = attr.value ();
		
		qDebug() << name << value;
	}
}

optional<bool> check_mount_point_read_only(const string mount_point) {
    ifstream file("/proc/mounts");
    if (!file.is_open()) {
        cout << "fails to open /proc/mounts" << endl;
        return nullopt;
    }
    string line;
    // Build a simple pattern: space, mount_point, space.
    string pattern = " " + mount_point + " ";
    while (getline(file, line)) {
        if (line.find(pattern) != string::npos) {
            cout << "found: " << mount_point << endl;
            // Return true if the line shows the partition is mounted read-only.
            return (line.find(" ro,") != string::npos || line.find(" ro ") != string::npos);
        }
    }
    cout << "not found: " << mount_point << endl;
    return false;
}

int run_fsck(const QString mount_point) {
	QProcess p;
	p.start("sudo", QStringList{
		"fsck",
		"-y",
		mount_point
	});
	if (! p.waitForFinished(10000)) {
		p.kill();
		qDebug() << "fsck on " << mount_point << " timeout";
		return 1;
	}
	if (p.exitStatus() == QProcess::NormalExit && p.exitCode() == 0) {
		qDebug() << "fsck on " << mount_point << " succeed";
		return 0;
	}
	qDebug() << "fsck on " << mount_point << " failed: " << p.readAll();
	return 1;
}

QByteArray readFile (const QString & fn) {
	QFile f (fn);
	if (! f.open (QFile::ReadOnly)) {
		return QByteArray ();
	}
	const auto bytes = f.readAll ();
	
	return bytes;
}

/*
 * Leaking secret keys into Git repositories is a pretty common security issue.
 * You can recover from it if you have key rotation already set up, but I want
 * to try this technique. I haven't seen it mentioned, but it might help:
 * 
 * Secret key files are mostly not touched by humans. They're moved and copied,
 * but not modified, and they're not really modifiable, and there's no
 * reason to modify them.
 * 
 * With that in mind, we'll prepend the text "SECRET_" before every secret
 * key that we generate. When signing new releases, we'll make sure that the
 * text is still there. 
 * 
 * If anyone sees the text "SECRET_" in the Git repo, followed by a bunch of 
 * binary (e.g. not in this file) that could mean a secret key was checked in.
 * This will also make the secret key files have a weird length, so they're
 * easier to see in a directory listing.
 */
QByteArray get_secret_canary () {
	return QString ("SECRET_").toUtf8 ();
}

int keygen () {
	if (sodium_init () < 0) {
		qDebug() << "sodium_init failed" << endl;
		return 1;
	}
	
	const auto secKeyFn = "release-signing-key.secret";
	//const auto pubKeyFn = "release-" + QString::fromUtf8 (get_machine_id ().mid (0, 8)) + ".pubkey";
	
	if (QFile::exists (secKeyFn)) {
		qDebug() << "Key file already exists. Delete it first if you want a new one.";
		qDebug() << secKeyFn;
		return 1;
	}
	
	QByteArray publicKey, secretKey;
	publicKey.resize (crypto_sign_PUBLICKEYBYTES);
	secretKey.resize (crypto_sign_SECRETKEYBYTES);
	
	crypto_sign_keypair ((uint8_t *)publicKey.data (), (uint8_t *)secretKey.data ());
	
	{
		QFile f (secKeyFn);
		f.open (QFile::WriteOnly);
		f.write (get_secret_canary ());
		f.write (secretKey);
		f.close ();
	}
	/*
	{
		QFile f (pubKeyFn);
		f.open (QFile::WriteOnly);
		f.write (publicKey);
		f.close ();
	}
	*/
	return 0;
}

// This writes the old format which is just a 64-byte binary signature with no wrapping
int sign_file_old (const QByteArray & secretKey, const QString & packageFn) {
	if (sodium_init () < 0) {
		qDebug() << "sodium_init failed" << endl;
		return 1;
	}
	
	const auto packageBytes = readFile (packageFn);
	
	QByteArray signature;
	signature.resize (crypto_sign_BYTES);
	
	if (crypto_sign_detached (
		(uint8_t *)signature.data (), 
		nullptr, 
		(const uint8_t *)packageBytes.constData (), 
		packageBytes.size (),
		(const uint8_t *)secretKey.constData ()
	) != 0) {
		qDebug () << "Failed to sign";
		return 1;
	}
	else {
		QFile f (packageFn + ".sig");
		f.open (QFile::WriteOnly);
		f.write (signature);
		f.close ();
		
		qDebug() << "Signed.";
		return 0;
	}
}

QByteArray public_key_from_secret_key (const QByteArray & secretKey) {
	if (secretKey.size () != crypto_sign_SECRETKEYBYTES) {
		throw string ("Secret key length is wrong");
	}
	
	QByteArray public_key;
	public_key.resize (crypto_sign_PUBLICKEYBYTES);
	
	crypto_sign_ed25519_sk_to_pk ((uint8_t *)public_key.data (), (const uint8_t *)secretKey.constData ());
	
	return public_key;
}

int sign_file_json (const QByteArray & secretKey, const QString & packageFn) {
	const auto packageBytes = readFile (packageFn);
	
	QByteArray signature;
	signature.resize (crypto_sign_BYTES);
	
	if (crypto_sign_detached (
		(uint8_t *)signature.data (), 
		nullptr, 
		(const uint8_t *)packageBytes.constData (), 
		packageBytes.size (),
		(const uint8_t *)secretKey.constData ()
	) != 0) {
		qDebug () << "Failed to sign";
		return 1;
	}
	else {
		const string version ("2019-07Jul-19");
		const string sigHex = QString::fromUtf8 (signature.toHex ()).toStdString ();
		
		const auto publicKey = public_key_from_secret_key (secretKey);
		
		const json j = {
			{"version", version},
			{"signatures", { 
				{QString::fromUtf8 (publicKey.toHex ()).toStdString (), {
					{"sig_hex", sigHex},
				}}
			}},
		};
		
		cout << j.dump () << endl;
		
		return 0;
	}
}

int sign_file_json_2 (const QByteArray & secretKey, const QString & packageFn)
{
	const auto packageBytes = readFile (packageFn);
	const auto fileHash = QCryptographicHash::hash (packageBytes, QCryptographicHash::Sha256).toHex ();
	
	auto expires = QDateTime::currentDateTimeUtc ().addDays (30);
	
	const json signed_j = {
		{"_type", "targets"},
		{"spec_version", "1.0.0"},
		{"delegations", {
			{"keys", {}},
			{"roles", json::array ()},
		}},
		{"expires", expires.toString (Qt::ISODate).toUtf8 ().toStdString ()},
		{"targets", {
			{packageFn.toUtf8 ().toStdString (), {
				{"hashes", {
					{"sha256", fileHash},
				}},
				{"length", packageBytes.size ()},
			}},
		}},
		{"version", 1},
	};
	
	const auto canonical_signed = signed_j.dump ();
	
	QByteArray signature;
	signature.resize (crypto_sign_BYTES);
	
	if (crypto_sign_detached (
		(uint8_t *)signature.data (),
		nullptr,
		(const uint8_t *)canonical_signed.data (),
		canonical_signed.size (),
		(const uint8_t *)secretKey.constData ()
	) != 0)
	{
		qDebug() << "Failed to sign";
		return 1;
	}
	
	const string version ("2020-04Apr-08");
	const string sigHex = QString::fromUtf8 (signature.toHex ()).toStdString ();
	
	const auto publicKey = public_key_from_secret_key (secretKey).toHex ().toStdString ();
	
	const json j = {
		{"signatures", {
			{
				{"keyid", publicKey},
				{"sig", sigHex},
			},
		}},
		{"signed", signed_j},
		{"version", version},
	};
	
	cout << j.dump () << endl;
	return 0;
}

QByteArray read_new_secret_key (const QString & secretKeyFn) {
	if (sodium_init () < 0) {
		throw string ("sodium_init failed");
	}
	
	const auto secretKeyWrapper = readFile (secretKeyFn);
	const auto expected_canary = get_secret_canary ();
	if (! secretKeyWrapper.startsWith (expected_canary)) {
		throw string ("Couldn't find secret key canary. Is this a secret key?");
	}
	
	return secretKeyWrapper.mid (expected_canary.size ());
}

string readFileToStdString (const QString & fn) {
	QFile f (fn);
	if (! f.open (QFile::ReadOnly)) {
		return "";
	}
	
	return f.readAll ().toStdString ();
}

string readFileToStdString (const QString & fn, int64_t limit) {
	QFile f (fn);
	if (! f.open (QFile::ReadOnly)) {
		return "";
	}
	
	return f.read (limit).toStdString ();
}

bool writeStdStringToFile (const string & path, const string & data)
{
	const auto temp_path = path + ".temp";
	{
		ofstream f;
		f.open (temp_path, ofstream::binary);
		if (! f.is_open ()) {
			return false;
		}
		
		f.write ((const char *)data.c_str (), data.size ());
		
		// TODO: error-check the write operation
	}
	
	if (rename (temp_path.c_str (), path.c_str ()) != 0) {
		return false;
	}
	
	return true;
}

optional <size_t> get_file_size (const string & path) {
	ifstream f;
	f.open (path, ifstream::binary);
	if (! f.is_open ()) {
		return nullopt;
	}
	
	f.seekg (0, ifstream::end);
	return f.tellg ();
}

string string_from_file (const string & fn) {
	ifstream f;
	f.open (fn, ifstream::binary);
	if (! f.is_open ()) {
		//cerr << "Couldn't read " << fn << endl;
		return string ();
	}
	string s;
	f.seekg (0, ifstream::end);
	s.resize (f.tellg ());
	f.seekg (0, ifstream::beg);
	f.read (&s [0], s.size ());
	const auto bytes_read = f.gcount ();
	s.resize (bytes_read);
	f.close ();
	
	return s;
}

int print_public_key (const QString & secretKeyFn) {
	const QByteArray secret_key = read_new_secret_key (secretKeyFn);
	const QByteArray public_key = public_key_from_secret_key (secret_key);
	
	cout << public_key.toHex ().toStdString () << endl;
	
	return 0;
}

int verify_old_signature (
	const QByteArray & sigBytes, 
	const QByteArray & packageBytes, 
	const QByteArray & publicKey
) {
	if (crypto_sign_verify_detached (
		(const uint8_t *)sigBytes.constData (), 
		(const uint8_t *)packageBytes.constData (), 
		packageBytes.size (), 
		(const uint8_t *)publicKey.constData ()
	) != 0) {
		qDebug() << "Failed to verify";
		return 1;
	}
	else {
		qDebug() << "Verified.";
		return 0;
	}
	
	return 1;
}

int verify_json_signature (
	const json & sig, 
	const uint8_t * data,
	const ssize_t data_length,
	const QByteArray & publicKeyring
) {
	json keyring_json;
	try {
		keyring_json = json::parse (publicKeyring.toStdString ());
	}
	catch (const nlohmann::json::exception &) {
		qDebug() << "Couldn't parse keyring JSON";
		return 1;
	}
	
	if (! keyring_json.is_array ()) {
		qDebug() << "keyring JSON isn't an array";
		return 1;
	}
	
	// TODO: Update this to 2 for more security once we've all gotten used to 
	// the whole signing process.
	
	const int num_sigs_required = 1;
	int num_sigs_found = 0;
	
	const auto version_iter = sig.find ("version");
	if (version_iter == sig.end ()) {
		qDebug() << "No 'version' field found";
		return 1;
	}
	const auto version = *version_iter;
	
	if (! version.is_string ()) {
		qDebug() << "'version' field should be a string";
		return 1;
	}
	
	if (version != "2019-07Jul-19") {
		qDebug() << "Don't know how to parse this signature JSON";
		return 1;
	}
	
	const auto sigs_iter = sig.find ("signatures");
	if (sigs_iter == sig.end ()) {
		qDebug() << "No 'signatures' field found";
		return 1;
	}
	const auto sigs = *sigs_iter;
	
	if (! sigs.is_object ()) {
		qDebug() << "'signatures' field should be an object";
		return 1;
	}
	
	for (const auto & pubKeyHex: keyring_json) {
		if (! pubKeyHex.is_string ()) {
			qDebug() << "Public key in keyring is not a string";
			return 1;
		}
		
		const auto iter = sigs.find (pubKeyHex);
		if (iter == sigs.end ()) {
			// That key isn't in the signature
			continue;
		}
		else {
			const auto sig = *iter;
			
			const QByteArray sigBytes = QByteArray::fromHex (QByteArray::fromStdString (sig ["sig_hex"]));
			const QByteArray publicKey = QByteArray::fromHex (QByteArray::fromStdString ( pubKeyHex));
			
			if (crypto_sign_verify_detached (
				(const uint8_t *)sigBytes.constData (),
				data,
				data_length,
				(const uint8_t *)publicKey.constData ()
			) != 0) {
				// An invalid signature immediately bails out, it's suspicious.
				qDebug() << "Failed to verify";
				return 1;
			}
			else {
				num_sigs_found++;
			}
		}
	}
	
	if (num_sigs_found >= num_sigs_required) {
		//qDebug() << "Verified";
		return 0;
	}
	
	qDebug() << "Failed to verify";
	return 1;
}

// Note this won't work on big files, because it has to load everything into RAM
// If we ever want to sign and verify really big files, there is "crypto_sign_state"
// in libsodium, but we're hoping to do delta updates someday anyway.

// In order to work with older signatures, we'll do this:
// Check if the file if exactly 64 bytes long.
// If it is, treat it as an old-style signature.
// If it's not, ignore the first 64 bytes and parse the rest as JSON.

// Older auto-updaters will only read the first 64 bytes of the new signatures,
// which means for the transition period we should fill those bytes with old-style
// signatures. When all the updaters in productions can verify new signatures,
// then we'll replace it with something funny like "this message is 64 bytes long!"

int verify_file (const QString & pubKeyFn, const QString & packageFn) {
	if (sodium_init () < 0) {
		qDebug() << "sodium_init failed" << endl;
		return 1;
	}
	
	const auto packageBytes = readFile (packageFn);
	const auto sigBytes = readFile (packageFn + ".sig");
	
	if (sigBytes.size () == 64) {
		// If it's an old signature, use the old location
		// that used to be fixed in updater.bash
		
		const auto publicKey = readFile ("installed-version/AlertWatch/public.key");
		return verify_old_signature (sigBytes, packageBytes, publicKey);
	}
	else if (sigBytes.size () < 64) {
		cerr << "Signature must be at least 64 bytes long" << endl;
		return 1;
	}
	else if (sigBytes.size () >= 4096) {
		cerr << "Signature is too big, this is suspicious, panicking" << endl;
		return 1;
	}
	else {
		json sig;
		try {
			// Skip the first 64 bytes reserved for the old signatures
			sig = json::parse (sigBytes.mid (64).toStdString ());
		}
		catch (const nlohmann::json::exception & e) {
			cerr << "Failed to verify, JSON parsing exception" << endl;
			cerr << e.what () << endl;
			return 1;
		}
		
		const auto publicKey = readFile (pubKeyFn);
		return verify_json_signature (
			sig, 
			(const uint8_t *)packageBytes.constData (), 
			packageBytes.size (), 
			publicKey
		);
	}
	
	return 1;
}

int make_file_unexecutable(const string & file_path) {
	// 0: no special permissions
	// 6: '110' owner has read and write permissions but not execute permission
	// 4: '100' group has read permission but not write or excute permission
	// 4: '100' others have read permission but not write or excute permission
	if (chmod(file_path.c_str(), 0644) == 1) {
		cerr << "Fail to make " << file_path << " unexecutable" << endl;
		return 1;
	}
	return 0;
}

void reconfigure () {
	const QStringList filenames = {
		"watchdog-config-local.json",
		"VsAlertSettings-local.xml",
		"api-key.txt",
		//"wifi.txt",
	};
	
	const QString src ("/media/ubuntu/VST_SD_config");
	const QString dest (".");
	const QString pubkey ("installed-version/AlertWatch/config.key");
	
	while (true) {
		// Make sure all the files we want exist
		for (const QString & filename: filenames) {
			if (! QFile::exists (src + "/" + filename)) {
				goto retry;
			}
			if (! QFile::exists (src + "/" + filename + ".sig")) {
				goto retry;
			}
		}
		
		// All the files probably exist.
		// Copy them and their signatures to temp locations
		for (const QString & filename: filenames) {
			QFile::copy (src + "/" + filename, dest + "/" + filename + ".temp");
			QFile::copy (src + "/" + filename + ".sig", dest + "/" + filename + ".temp.sig");
		}
		
		// Verify their signatures
		for (const QString & filename: filenames) {
			if (verify_file (pubkey, dest + "/" + filename + ".temp") != 0) {
				// If the signature is bad, rename it so we won't bother copying
				// everything again.
				// This doesn't work yet because the SD card config
				// partition is not user-writable. 
				QFile::rename (src + "/" + filename + ".sig", src + "/" + filename + ".badsig");
				// Also add an extra time penalty
				QThread::sleep (10);
				goto retry;
			}
		}
		
		// Move them into the final locations and delete the signatures
		for (const QString & filename: filenames) {
			// The libc rename will atomically overwrite the dest file
			// The QFile::rename won't
			rename (
				(dest + "/" + filename + ".temp").toUtf8 ().constData (),
				(dest + "/" + filename).toUtf8 ().constData ()
			);
			//QFile::remove (dest + "/" + filename);
			//QFile::rename (dest + "/" + filename + ".temp", dest + "/" + filename);
			QFile::remove (dest + "/" + filename + ".temp.sig");
		}
		
		break;
		
		// If anything fails, try again later
		retry:
		QThread::sleep (2);
	}
}

int check_wifi_config (const QString & perSensorFn) {
	Wifi::NetworkList c (readFileToStdString (perSensorFn));
	
	if (c.parseResult.valid) {
		cerr << "Valid" << endl;
		for (const auto & network: c.networks) {
			cerr << network.ssid << ": " << network.password << endl;
		}
		return 0;
	}
	else {
		qDebug () << "Invalid";
		for (const auto & error: c.parseResult.errors) {
			cerr << error << endl;
		}
		return 1;
	}
}

void debug_dynamic_settings () {
	{
		DynamicSettings ds;
		qDebug() << ds.to_string ();
	}
}

int curl_version_test () {
	// Only Persees have to do this
	
	switch (Platform::get ()) {
		case Platform::Platform::Persee:
			break;
		default:
			return 0;
	}
	
	{
		const string expected ("7.79.1-20210923");
		const auto actual = LIBCURL_VERSION;
		
		if (expected != actual) {
			cerr << "LIBCURL_VERSION doesn't match expected. This binary was built wrong." << endl;
			cerr << "Expected: " << expected << endl;
			cerr << "Actual: " << actual << endl;
			return 1;
		}
	}
	
	{
		const string expected ("libcurl/7.79.1-20210923 OpenSSL/3.1.0 zlib/1.2.8");
		const auto actual = curl_version ();
		
		if (expected != actual) {
			cerr << "curl_version () doesn't match expected. This binary picked up the wrong library at run-time." << endl;
			cerr << "Expected: " << expected << endl;
			cerr << "Actual: " << actual << endl;
			return 1;
		}
	}
	
	return 0;
}

int fix_sdcard_mountpoint () {
	cerr << "Fixing SD card mountpoint..." << endl;
	
	struct stat statbuf;
	
	auto rc = stat ("/media/ubuntu/VST_SD", &statbuf);
	if (rc != 0) {
		cerr << "Couldn't stat mountpoint" << endl;
		return 1;
	}
	
	if (statbuf.st_uid == 1000 && statbuf.st_gid == 1000) {
		cerr << "Mountpoint already owned by 1000:1000" << endl;
		return 0;
	}
	
	
	
	return 0;
}

int run_utility_command (const QStringList & args) {
	const auto cmd = args [1];
	if (cmd == "help") {
		qDebug() << "Available commands:";
		
		const std::vector <QString> cmds = {
			"debug-dynamic-settings",
			"debug-time",
			"debug-wifi-config",
			"delta-downloader",
			"help",
			"keygen",
			"print-public-key",
			"sign-file",
			"state-machine-print",
			"state-machine-test",
			"updater",
			"verify-config",
			"verify-file",
			"test-health-check",
			"...",
		};
		
		for (const auto s: cmds){
			qDebug() << s;
		}
	}
	else if (cmd == "debug-dynamic-settings") {
		debug_dynamic_settings ();
		return 0;
	}
	else if (cmd == "debug-time") {
		qDebug () << QDateTime::currentDateTimeUtc ().toString (Qt::ISODate);
		return 0;
	}
	else if (cmd == "debug-json-exception") {
		HeartbeatReply r ("} obviously not valid JSON!");
		return 0;
	}
	else if (cmd == "debug-xml") {
		debug_xml_2 ();
		return 0;
	}
	else if (cmd == "delta-downloader") {
		return DeltaDownloader::run (args);
	}
	else if (cmd == "detect-cameras") {
		const auto detected_cameras = Utils::detect_cameras ();
		const auto j = nlohmann::json {
			{"azure_kinect", detected_cameras.azure_kinect},
			{"orbbec_astra", detected_cameras.orbbec_astra},
			{"orbbec_astra_pro_plus", detected_cameras.orbbec_astra_pro_plus},
			{"lines", detected_cameras.lines},
		};
		cout << j.dump (4) << endl;
		return 0;
	}
	else if (cmd == "connect-to-wifi") {
		return AutoWifi::run_auto_wifi (args);
	}
	else if (cmd == "install-hook") {
		return InstallHook::run (args);
	}
	else if (cmd == "updater") {
		return Updater::run_updater (args);
	}
	else if (cmd == "updater_2") {
		return Updater::run_updater_2 (args);
	}
	else if (cmd == "updater_usb") {
		return Updater::run_updater_usb (args);
	}
	else if (cmd == "verify-config") {
		if (args.size () >= 3) {
			const auto configFn = args [2];
			
			WatchdogConfig config;
			config.load_from_file(configFn);
			
			if (! config.parseResult.valid) {
				qDebug() << "QE2WMYNJ Invalid config fields:";
				for (const auto name: config.parseResult.errors) {
					qDebug() << QString::fromStdString (name);
				}
				
				return 1;
			}
			else {
				return 0;
			}
		}
		else {
			qDebug () << "Usage: AlertWatch verify-config configs/versioned.json";
			return 1;
		}
	}
	else if (cmd == "debug-wifi-config") {
		if (args.size () >= 3) {
			const auto configFn = args [2];
			
			return check_wifi_config (configFn);
		}
		else {
			qDebug() << "Usage: AlertWatch debug-wifi-config wifi-config.json";
			return 1;
		}
	}
	else if (cmd == "expect-file-sha512") {
		if (args.size () < 4) {
			cerr << "Usage: AlertWatch expect-file-sha512 <path> <expected SHA512 hex>" << endl;
			return 1;
		}
		
		if (Updater::expect_file_sha512 (args [2], args [3])) {
			return 0;
		}
		else {
			return 1;
		}
	}
	else if (cmd == "keygen") {
		return keygen ();
	}
	else if (cmd == "network-address-test") {
		return Network::test ();
	}
	else if (cmd == "ping-server") {
		return PingServer::run (args);
	}
	else if (cmd == "sign-file-old") {
		if (args.size () >= 4) {
			const auto secretKeyFn = args [2];
			const auto secretKey = read_new_secret_key (secretKeyFn);
			
			const auto packageFn = args [3];
			return sign_file_old (secretKey, packageFn);
		}
		else {
			qDebug() << "Usage: AlertWatch sign-file-old <alice.secret> <VirtuAlert-v1.tar.gz>";
			return 1;
		}
	}
	else if (cmd == "sign-file") {
		// This should be called manually
		
		if (args.size () >= 4) {
			const auto secretKeyFn = args [2];
			const auto secretKey = read_new_secret_key (secretKeyFn);
			
			const auto packageFn = args [3];
			return sign_file_json (secretKey, packageFn);
		}
		else {
			qDebug() << "Usage: AlertWatch sign-file <alice.secret> <VirtuAlert-v10.1.1.tar.gz>";
			return 1;
		}
	}
	else if (cmd == "sign-file-2") {
		if (args.size () >= 4) {
			const auto secretKeyFn = args [2];
			const auto secretKey = read_new_secret_key (secretKeyFn);
			
			const auto packageFn = args [3];
			return sign_file_json_2 (secretKey, packageFn);
		}
		else {
			qDebug() << "Usage: AlertWatch sign-file-2 <alice.secret> <VirtuAlert-v10.1.1.tar.gz>";
			return 1;
		}
	}
	else if (cmd == "verify-file") {
		// !! This is called by the updater, don't break it
		// If you do break it, break it hard, make it return 1 if the
		// syntax is bad or something.
		
		if (args.size () >= 4) {
			const auto pubKeyFn = args [2];
			const auto packageFn = args [3];
			return verify_file (pubKeyFn, packageFn);
		}
		else {
			qDebug() << "Usage: AlertWatch verify-file <public.key> <VirtuAlert-v10.1.1.tar.gz>";
			return 1;
		}
	}
	else if (cmd == "print-public-key") {
		// Dumps the public key from a secret key file.
		// Use this instead of opening the secret key file by hand.
		
		if (args.size () >= 3) {
			print_public_key (args [2]);
		}
		else {
			qDebug() << "Usage: AlertWatch print-public-key <alice.secret>";
			return 1;
		}
	}
	else if (cmd == "state-machine-test") {
		return Decision::test ();
	}
	else if (cmd == "updater-state-machine-test") {
		return InnerUpdaterDecision::test ();
	}
	else if (cmd == "cloud-config-test") {
		return CloudConfig::test ();
	}
	else if (cmd == "sep-parse-test") {
		return sep_parse_test ();
	}
	else if (cmd == "release-tests") {
		// Run all tests that should gate make-release
		if (VirtuSense::SystemControl::InstallCerts::test () != 0)
		{
			cerr << "InstallCerts::test failed" << endl;
			return 1;
		}
		if (Wifi::test () != 0) {
			cerr << "WiFi::test failed" << endl;
			return 1;
		}
		if (DeltaDownloader::test () != 0) {
			cerr << "DeltaDownloader::test failed" << endl;
			return 1;
		}
		if (ChromiumSubprocess::test () != 0) {
			cerr << "ChromiumSubprocess::test failed" << endl;
			return 1;
		}
		if (cloud_config_test () != 0) {
			return 1;
		}
		if (Decision::test () != 0) {
			return 1;
		}
		if (InnerUpdaterDecision::test () != 0) {
			return 1;
		}
		if (sep_parse_test () != 0) {
			return 1;
		}
		if (AutoReboot::Tests::reboot_condition_test () != 0) {
			return 1;
		}
		if (curl_version_test () != 0) {
			return 1;
		}
		if (watchdog_config_test () != 0) {
			cerr << "config_test failed" << endl;
			return 1;
		} 
		if (HW_Watchdog::test () != 0) {
			return 1;
		}
		
		return 0;
	}
	else if (cmd == "fix-sdcard-mountpoint") {
		return fix_sdcard_mountpoint ();
	}
	else if (cmd == "test-curl") {
		return VirtuSense::Subcommands::test_curl ();
	}
	else if (cmd == "test-microphone") {
		// 7433QBVB
		// There should be a better way to do this, by separating interface
		// and implementation, but I don't trust C++'s inheritance to do it
		// safely. In C# or Rust or a dynamic language I would feel safer.
		
		const IoThreadConfig io_config;
		IoThread io_thread (io_config);
		DayLogger logger ("./VST_SD/alert_watch_logs", "_microphone.txt");
		const VirtuSense::Microphone::Settings settings;
		const auto rc = VirtuSense::Microphone::setup (io_thread, logger, settings);
		
		io_thread.join (10 * 1000);
		
		if (rc == VirtuSense::Microphone::EError::Ok) {
			cerr << "Ok" << endl;
			return 0;
		}
		else {
			cerr << "Error" << endl;
			string e;
			switch (rc) {
				case VirtuSense::Microphone::EError::ImpossibleState:
					e = "UKYJBEAN ImpossibleState";
					break;
				case VirtuSense::Microphone::EError::MicrophoneNotConnected:
					e = "7YVXMVPO MicrophoneNotConnected";
					break;
				case VirtuSense::Microphone::EError::EchoNotCanceled:
					e = "6QW36T3Y EchoNotCanceled";
					break;
				case VirtuSense::Microphone::EError::DefaultSourceNotSet:
					e = "2A7RB6VM DefaultSourceNotSet";
					break;
				case VirtuSense::Microphone::EError::VolumeNotSet1:
					e = "4MIOVPD2 VolumeNotSet1";
					break;
				case VirtuSense::Microphone::EError::VolumeNotSet2:
					e = "BINYOXBC VolumeNotSet2";
					break;
				default:
					e = "RUKKNSKJ Test rig doesn't know about this error";
					break;
			}
			cerr << e << endl;
			return 1;
		}
	}
	else if (cmd == "test-health-check") {
		// 7433QBVB
		
		const IoThreadConfig io_config;
		IoThread io_thread(io_config);
		DayLogger hc_logger("./VST_SD/alert_watch_logs", "_health_check.txt");
		DayLogger sc_logger("./VST_SD/smartctl_logs", "_smartctl.txt");
		DayLogger hw_logger("./VST_SD/alert_watch_logs", "_hw_watchdog.txt");
		HW_Watchdog::WatchdogManager hw_watchdog_manager(io_thread, hw_logger);
		HealthCheck::HealthCheckManager hc_manager = HealthCheck::HealthCheckManager(io_thread, hc_logger, sc_logger, "/home/vst/VirtuSense/VirtuAlert/alert_watch_persistent/firmware.sqlite", hw_watchdog_manager);
		const auto reuslt = hc_manager.run_healthcheck();
		
		io_thread.join(10 * 1000);

		cerr << reuslt.dump(4) << endl;
		return 0;
	}
	else if (cmd == "test-sd-read-only-fix") {
		// check if ubuntu--vg-root--blue is mount as read-only
		if (check_mount_point_read_only("/dev/mapper/ubuntu--vg-root--blue / ext4 ro,relatime")) {
			// run fsck on ubuntu--vg-root--blue and reboot
			// attempt two times, the first run might only partially fix the issue.
			for (int i = 0; i < 2; i++) {
				if (run_fsck("/dev/mapper/ubuntu--vg-root--blue") == 0) {
					cout << "fsck succeed, ready to reboot" << endl;
					return 0;
				}
			}
			// if a fsck on ubuntu--vg-root--blue failed, do not reboot, since it might fails to boot up the system.
			cout << "fsck failed, will not reboot" << endl;
		}
		// check if ubuntu--vg-data is mount as read-only
		else if (check_mount_point_read_only("/dev/mapper/ubuntu--vg-data /data ext4 ro,relatime")) {
			cout << "only ubuntu--vg-data is mount as read-only, ready to reboot" << endl;
			return 0;
		}
		// if both partitions are not ro, do nothing
		return 0;
	}
	else if (cmd == "install-certs") {
		return VirtuSense::SystemControl::InstallCerts::cmd_install_certs (args);
	}else if (cmd == "reboot") {
		Singleton<RebootReasonMgr>::Instance().write_reboot_reason(ERebootReason::Network_Loss);
		auto info = Singleton<RebootReasonMgr>::Instance().get_reboot_info();
		cout << info << endl;
		return 0;
	}
	else {
		qDebug() << "Unknown command";
		return 1;
	}
	
	return 1;
}



CurlGuard::CurlGuard () {
	curl_global_init (CURL_GLOBAL_ALL);
}

CurlGuard::~CurlGuard () {
	curl_global_cleanup ();
}

bool video_loopback_exists () {
	return QFile::exists ("/dev/video0");
}

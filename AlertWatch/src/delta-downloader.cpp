#include "delta-downloader.h"

#include <cstdint>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include <QDir>
#include <QProcess>

#include "curl/curl.h"
#include "json.hpp"

#include "updater.h"
#include "utils.h"

namespace DeltaDownloader {

using namespace std;
using json = nlohmann::json;

struct DeltaDownloadFile {
	string sha512sum;
	string server_name;
	string client_name;
	uint64_t len;
};

struct DeltaDownloadList {
	vector <DeltaDownloadFile> files;
};

bool download (
	const QString & src_url,
	const QString & dest_path
)
{
	const QString curl_name (Platform::curl_name ());
	
	const auto continue_at = get_file_size (dest_path.toUtf8 ().toStdString ()).value_or (0);
	
	if (QProcess::execute (curl_name, QStringList {
		"--silent",
		"--fail",
		"--continue-at",
		QString::number (continue_at),
		"-o",
		dest_path,
		src_url,
	}) != 0) {
		cerr << "curl failed" << endl;
		return false;
	}
	
	return true;
}

void clean_test_dir (const QString & random_name) {
	QFile::remove (random_name + "/src.txt");
	QFile::remove (random_name + "/dest.txt");
	QDir ().rmdir (random_name);
}

int test () {
	const QString random_name ("temp_SNEKLS6Q");
	clean_test_dir (random_name);
	QDir ().mkpath (random_name);
	
	if (! writeStdStringToFile (random_name.toUtf8 ().toStdString () + "/src.txt", "abcd\n")) {
		cerr << "Can't make bogus source file" << endl;
		return 1;
	}
	
	const auto working_dir = QDir ().absolutePath ();
	const auto src_url = "file://" + working_dir + "/" + random_name + "/src.txt";
	const auto dest_path = random_name + "/dest.txt";
	
	const QString curl_name (Platform::curl_name ());
	
	if (QProcess::execute (curl_name, QStringList {
		"--silent",
		"-o",
		random_name + "/dest.txt",
		"file://" + working_dir + "/" + random_name + "/src.txt",
	}) != 0) {
		cerr << "curl failed during initial download" << endl;
		return 1;
	}
	
	if (readFileToStdString (random_name + "/dest.txt") != "abcd\n") {
		cerr << "initial download was wrong" << endl;
		return 1;
	}
	
	if (! writeStdStringToFile (random_name.toUtf8 ().toStdString () + "/src.txt", "abcd\nefgh\n")) {
		cerr << "Can't extend bogus source file" << endl;
		return 1;
	}
	
	const auto size_opt = get_file_size (random_name.toUtf8 ().toStdString () + "/dest.txt");
	if (size_opt == nullopt) {
		cerr << "Destination file doesn't exist even though it should" << endl;
		return 1;
	}
	const auto size = *size_opt;
	
	if (size != 5) {
		cerr << "Destination file should have size of 5 bytes" << endl;
		return 1;
	}
	
	if (QProcess::execute (curl_name, QStringList {
		"--silent",
		"-o",
		random_name + "/dest.txt",
		"--continue-at",
		QString::number (size),
		"file://" + working_dir + "/" + random_name + "/src.txt",
	}) != 0) {
		cerr << "curl failed during resumed download" << endl;
		return 1;
	}
	
	if (readFileToStdString (random_name + "/dest.txt") != "abcd\nefgh\n") {
		cerr << "resumed download was wrong" << endl;
		return 1;
	}
	
	clean_test_dir (random_name);
	QDir ().mkpath (random_name);
	
	if (! writeStdStringToFile (random_name.toUtf8 ().toStdString () + "/src.txt", "abcd\n")) {
		cerr << "Can't make bogus source file" << endl;
		return 1;
	}
	
	if (! download (src_url, dest_path)) {
		cerr << "DeltaDownloader::download failed" << endl;
		return 1;
	}
	
	if (readFileToStdString (dest_path) != "abcd\n") {
		cerr << "initial download was wrong" << endl;
		return 1;
	}
	
	if (! writeStdStringToFile (random_name.toUtf8 ().toStdString () + "/src.txt", "abcd\nefgh\n")) {
		cerr << "Can't extend bogus source file" << endl;
		return 1;
	}
	
	if (! download (src_url, dest_path)) {
		cerr << "DeltaDownloader::download failed" << endl;
		return 1;
	}
	
	if (readFileToStdString (dest_path) != "abcd\nefgh\n") {
		cerr << "resumed download was wrong" << endl;
		return 1;
	}
	
	clean_test_dir (random_name);
	return 0;
}

void delete_unexpected_files (const DeltaDownloadList & ddl) {
	{
		set <string> expected_partials;
		for (const auto & file: ddl.files) {
			expected_partials.insert (file.sha512sum);
		}
		
		const auto partial_entries = QDir ("delta-downloads/partial").entryInfoList (QDir::Files);
		
		for (const auto & actual_file: partial_entries) {
			if (expected_partials.find (actual_file.fileName ().toUtf8 ().toStdString ()) == expected_partials.end ()) {
				QFile::remove (actual_file.filePath ());
			}
		}
	}
	
	{
		set <string> expected_completes;
		for (const auto & file: ddl.files) {
			expected_completes.insert (file.client_name);
		}
		
		const auto partial_entries = QDir ("delta-downloads/complete").entryInfoList (QDir::Files);
		
		for (const auto & actual_file: partial_entries) {
			if (expected_completes.find (actual_file.fileName ().toUtf8 ().toStdString ()) == expected_completes.end ()) {
				QFile::remove (actual_file.filePath ());
			}
		}
	}
}

optional <DeltaDownloadList> parse_ddl_string (const string & s) {
	if (s.empty ()) {
		cerr << "DDL file empty or couldn't be opened" << endl;
		return nullopt;
	}
	
	DeltaDownloadList output;
	
	try {
		const auto j = json::parse (s);
		
		const auto files = j ["files"];
		for (const auto & file: files) {
			DeltaDownloadFile output_file;

			output_file.sha512sum = static_cast<std::string> (file["sha512sum"]);
			output_file.server_name = static_cast<std::string> (file["server_name"]);
			output_file.client_name = static_cast<std::string> (file["client_name"]);
			output_file.len = static_cast<std::uint64_t> (file["len"]);

			if (output_file.len == 0 || output_file.len > (uint64_t)32 * 1024 * 1024 * 1024) {
				cerr << "Error: File size is 0 or over 32 GiB" << endl;
				return nullopt;
			}
			
			output.files.push_back (output_file);
		}
	}
	catch (exception &) {
		cerr << "Error while parsing JSON" << endl;
		return nullopt;
	}
	
	return output;
}

optional <DeltaDownloadList> download_ddl_file (
	const QString & repo_url,
	const QString & ddl_name
) {
	const auto repo_file_path = repo_url.mid (7);
	const auto s = readFileToStdString (repo_file_path + "/delta-download-lists/" + ddl_name);
	
	return parse_ddl_string (s);
}

int run (QStringList args) {
	if (args.size () < 6) {
		cerr << "Usage: AlertWatch delta-downloader <HTTPS directory | local directory> <DDL name> <creds> <keyring>" << endl;
		return 1;
	}
	
	const auto & repo_url = args [2];
	const auto & ddl_name = args [3];
	const auto & creds = args [4];
	const auto & keyring_file = args [5];
	
	bool use_http = false;
	bool use_file = false;
	
	if (repo_url.startsWith ("file://")) {
		use_file = true;
	}
	else if (repo_url.startsWith ("http://")) {
		use_http = true;
		
		cerr << "HTTP(S) not implemented yet" << endl;
		return 1;
	}
	else if (repo_url.startsWith ("https://")) {
		use_http = true;
		
		cerr << "HTTP(S) not implemented yet" << endl;
		return 1;
	}
	else {
		cerr << "URL schema not recognized" << endl;
		return 1;
	}
	
	optional <DeltaDownloadList> ddl_opt;
	if (use_file) {
		ddl_opt = download_ddl_file (repo_url, ddl_name);
	}
	if (use_http) {
		cerr << "HTTP(S) DDL downloads not implemented" << endl;
		return 1;
	}
	
	if (! ddl_opt) {
		cerr << "Couldn't download DDL" << endl;
		return 1;
	}
	const auto ddl = *ddl_opt;
	
	QDir ().mkpath ("delta-downloads/partial");
	QDir ().mkpath ("delta-downloads/complete");
	
	delete_unexpected_files (ddl);
	
	return 0;
}

}

#include "tester/hash-repo.h"

#include <fstream>
#include <iostream>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>

#include "tester/file-name-and-hash.h"
#include "tester/qstring-conversions.h"

using namespace std;

void copy (const string & src, const string & dest) {
	//cerr << src << " --> " << dest << endl;
	QFile::copy (to_qstring (src), to_qstring (dest));
}

string get_typed_hash_repo (
	const string & hash_repo_root, 
	const EHashRepoType type
) {
	return hash_repo_root + "/" + hash_repo_type_names [(int)type];
}

void copy_into_hash_repo (
	const FileNameAndHash & fnah, 
	const string & hash_repo_root,
	EHashRepoType type
) {
	const auto root = get_typed_hash_repo (hash_repo_root, type);
	
	// Why the heck did I set up this m_matches thing, it's such a pain
	const auto fnah2 = fnah.rehashed ();
	
	copy (fnah2.filename (), root + "/" + get_hash_repo_path (
		root,
		fnah2.sha256 ()
	).name);
}

void copy_string_into_hash_repo (
	const string & data,
	const string & hash_repo_root,
	EHashRepoType type
) {
	const auto root = get_typed_hash_repo (hash_repo_root, type);
	
	const auto sha256 = get_hash_of_string (data);
	const auto dest_fn = root + "/" + get_hash_repo_path (
		root,
		sha256.toStdString ()
	).name;
	
	ofstream f;
	f.open (dest_fn, ofstream::binary);
	
	f << data;
}

QByteArray get_hash_of_string (string json_s) {
	return QCryptographicHash::hash (QByteArray::fromStdString (json_s), QCryptographicHash::Sha256).toHex ();
}

PrefixResult find_direntry_with_prefix (
	const string & path,
	const string & prefix
) {
	const auto candidates = QDir (to_qstring (path)).entryList (QDir::Files | QDir::Dirs);
	
	QString result;
	bool found_one = false;
	
	const auto hash_q = to_qstring (prefix);
	
	for (const auto & candidate: candidates) {
		if (candidate.startsWith (hash_q)) {
			if (! found_one) {
				result = candidate;
				found_one = true;
			}
			else {
				return PrefixResult {
					PrefixResultType::Ambiguous,
					"",
				};
			}
		}
	}
	
	if (found_one) {
		return PrefixResult {
			PrefixResultType::Found,
			to_std_string (result),
		};
	}
	else {
		return PrefixResult {
			PrefixResultType::NotFound,
			prefix,
		};
	}
}

PrefixResult get_hash_repo_path (
	const string & hash_repo_root,
	const string & prefix
) {
	if (prefix.size () < 8) {
		// I don't know much about C++ exceptions but logic_error looks like a good one.
		throw logic_error ("Hash must be at least 8 characters");
	}
	
	const auto path = hash_repo_root + "/" + prefix.substr (0, 2);
	QDir ().mkpath (to_qstring (path));
	
	auto result = find_direntry_with_prefix (path, prefix);
	result.name = prefix.substr (0, 2) + "/" + result.name;
	return result;
}

string get_hash_repo_path (
	const string & hash_repo_root, 
	const EHashRepoType type, 
	const string & prefix
) {
	const auto path = get_typed_hash_repo (hash_repo_root, type);
	const auto result = get_hash_repo_path (path, prefix);
	
	switch (result.type) {
		case PrefixResultType::Found:
			return path + "/" + result.name;
		case PrefixResultType::Ambiguous:
			throw logic_error ("Hash is ambiguous");
		case PrefixResultType::NotFound:
			throw logic_error ("No hashed object with prefix '" + prefix + "'");
		default:
			throw logic_error ("Unhandled case");
	}
}

QByteArray get_hash_of_file (QString fn) {
	QCryptographicHash hash (QCryptographicHash::Sha256);
	
	if (! fn.isEmpty ()) {
		QFile f (fn);
		f.open (QFile::ReadOnly);
		hash.addData (&f);
	}
	
	return hash.result ();
}

string get_string_hash_of_file (const string & fn) {
	return get_hash_of_file (QString::fromUtf8 (QByteArray::fromStdString (fn))).toHex ().toStdString ();
}

void use_hash_repo (FileNameAndHash & fnah, const string & hash_repo_root, EHashRepoType type) {
	fnah = FileNameAndHash::from_hash_repo (hash_repo_root, type, fnah.sha256 ());
}

bool file_matches_hash (const FileNameAndHash & fnah) {
	auto copy = fnah;
	return copy.rehash ();
}

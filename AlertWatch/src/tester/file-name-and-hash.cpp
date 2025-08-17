#include "tester/file-name-and-hash.h"

#include <stdexcept>

#include "tester/hash-repo.h"
#include "tester/read-file.h"

using namespace std;

FileNameAndHash::FileNameAndHash ():
	m_filename (),
	m_sha256 (),
	m_matches (false)
{}

FileNameAndHash FileNameAndHash::from_hash_repo (
	const string & hash_repo_root,
	EHashRepoType type,
	const string & hash
) {
	FileNameAndHash fnah;
	fnah.m_sha256 = hash;
	fnah.m_filename = get_hash_repo_path (hash_repo_root, type, hash);
	fnah.m_matches = true;
	return fnah;
}

FileNameAndHash FileNameAndHash::from_file (
	const string & fn
) {
	FileNameAndHash fnah;
	fnah.m_sha256 = "";
	fnah.m_filename = fn;
	fnah.m_matches = false;
	return fnah;
}

FileNameAndHash FileNameAndHash::from_untrusted (
	const std::string & fn,
	const std::string & sha256
) {
	FileNameAndHash fnah;
	fnah.m_sha256 = sha256;
	fnah.m_filename = fn;
	fnah.m_matches = false;
	return fnah;
}

FileNameAndHash FileNameAndHash::rehashed () const {
	auto copy = *this;
	copy.rehash ();
	return copy;
}

bool FileNameAndHash::rehash () {
	const auto old_sha256 = m_sha256;
	
	m_sha256 = get_string_hash_of_file (m_filename);
	m_matches = true;
	
	return old_sha256 == m_sha256;
}

string FileNameAndHash::untrusted_filename () const {
	return m_filename;
}

string FileNameAndHash::filename () const {
	if (! m_matches) {
		throw logic_error ("FileNameAndHash::m_matches is false");
	}
	return m_filename;
}

string FileNameAndHash::sha256 () const {
	if (m_sha256.empty ()) {
		throw logic_error ("FileNameAndHash::m_sha256 is empty");
	}
	return m_sha256;
}

FileNameHashAndContent::FileNameHashAndContent (const string & fn) {
	m_content = string_from_file (fn);
	m_fnah.m_filename = fn;
	m_fnah.m_sha256 = get_hash_of_string (m_content).toStdString ();
	m_fnah.m_matches = true;
}

FileNameAndHash FileNameHashAndContent::fnah () const {
	return m_fnah;
}

string FileNameHashAndContent::content () const {
	return m_content;
}

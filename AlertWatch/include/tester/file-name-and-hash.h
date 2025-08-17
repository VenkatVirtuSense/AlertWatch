#pragma once

#include <string>

#include "tester/hash-repo.h"

struct FileNameHashAndContent;

// Upholds the invariant that the filename, if accessed, matches the hash

struct FileNameAndHash {
	friend struct FileNameHashAndContent;
	
	FileNameAndHash ();
	
	static FileNameAndHash from_hash_repo (
		const std::string & hash_repo_root,
		EHashRepoType type,
		const std::string & sha256
	);
	
	// Lazy - The file isn't hashed until later.
	// Accessing the hash before calling rehash () throws.
	
	static FileNameAndHash from_file (
		const std::string & fn
	);
	
	static FileNameAndHash from_untrusted (
		const std::string & fn,
		const std::string & sha256
	);
	
	// Hashes the file and returns a new FNAH with m_matches == true so that
	// the filename can be used. Compare with the original to tell if the 
	// original already matched.
	
	FileNameAndHash rehashed () const;
	
	// Rehashes in-place. Returns true if we already matched.
	
	bool rehash ();
	
	// Throws if the file was never hashed
	
	std::string filename () const;
	
	// Never throws, but may not match the hash
	
	std::string untrusted_filename () const;
	
	// Throws if the hash is blank
	
	std::string sha256 () const;
	
protected:
	std::string m_filename;
	std::string m_sha256;
	bool m_matches;
};

struct FileNameHashAndContent {
	FileNameHashAndContent (const std::string & filename);
	
	FileNameAndHash fnah () const;
	std::string content () const;
	
protected:
	FileNameAndHash m_fnah;
	std::string m_content;
};

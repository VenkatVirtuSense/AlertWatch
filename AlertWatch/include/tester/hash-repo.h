#pragma once

#include <string>

#include <QByteArray>
#include <QString>

#include "prefix-result.h"

struct FileNameAndHash;

enum class EHashRepoType {
	Oni = 0,
	Inputs,
	Outputs,
	TestCases,
};

const std::string hash_repo_type_names [] = {
	"oni",
	"inputs",
	"outputs",
	"test-cases",
};

PrefixResult find_direntry_with_prefix (const std::string & path, const std::string & prefix);

PrefixResult get_hash_repo_path (
	const std::string & hash_repo_root,
	const std::string & hash
);

std::string get_hash_repo_path (
	const std::string & hash_repo_root, 
	const EHashRepoType type, 
	const std::string & hash
);

QByteArray get_hash_of_string (std::string json_s);
QByteArray get_hash_of_file (QString fn);
std::string get_string_hash_of_file (const std::string & fn);

// Use the hash to locate the file and overwrite any previous filename

void use_hash_repo (FileNameAndHash & fnah, const std::string & hash_repo_root, EHashRepoType type);
bool file_matches_hash (const FileNameAndHash & fnah);

void copy (const std::string & src, const std::string & dest);

void copy_into_hash_repo (
	const FileNameAndHash & fnah, 
	const std::string & hash_repo_root,
	EHashRepoType type
);

void copy_string_into_hash_repo (
	const std::string & data,
	const std::string & hash_repo_root,
	EHashRepoType type
);

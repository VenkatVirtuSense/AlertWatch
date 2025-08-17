#pragma once

#include <string>

/*
e.g. If /Foo contains files /Foo/blah, /Foo/bluh, and /Foo/something,
then find_direntry_with_prefix ("/Foo", "som") --> "something"
and find_direntry_with_prefix ("/Foo", "bl") throws an exception for ambiguity.
*/

// I miss tagged unions
enum class PrefixResultType {
	Found,
	Ambiguous,
	NotFound,
};

struct PrefixResult {
	PrefixResultType type;
	// Only valid if type is Found
	std::string name;
};

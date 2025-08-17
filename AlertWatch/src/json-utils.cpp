#include "json-utils.h"

using namespace nlohmann;
using namespace std;

bool readString (const json & j, const string & key, QString & output) {
	const auto iter = j.find (key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (! value.is_string ()) {
		return false;
	}

	output = QString::fromStdString (value.get<std::string> ());
	return true;
}

bool readStdString (const json & j, const string & key, string & output) {
	const auto iter = j.find (key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (! value.is_string ()) {
		return false;
	}

	output = value.get<std::string> ();
	return true;
}

bool readI32 (const json & j, const string & key, int32_t & output) {
	const auto iter = j.find (key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (value.is_number ()) {
		output = value;
		return true;
	}
	else if (value.is_string ()) {
		try {
			output = std::stoi (value.get <string> ());
			return true;
		}
		catch (const exception &) {
			return false;
		}
	}
	
	return false;
}

bool readBool (const json & j, const string & key, bool & output) {
	const auto iter = j.find (key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (value.is_boolean ()) {
		output = value;
		return true;
	}
	else if (value.is_string ()) {
		if (value == "true") {
			output = true;
			return true;
		}
		else if (value == "false") {
			output = false;
			return true;
		}
		else {
			return false;
		}
	}
	return false;
}

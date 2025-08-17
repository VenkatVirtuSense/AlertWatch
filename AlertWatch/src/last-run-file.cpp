#include "last-run-file.h"

#include <cstdio>
#include <fstream>
#include <vector>
#include "json.hpp"

#include "utils.h"

using json = nlohmann::json;
using namespace std;

const QString filename ("/run/virtualert/alert-watch-last-run-fhZdyODpH3s.json");

LastRun::LastRun (): existed (false) {
	read ();
}

struct StringReadPair {
	string key;
	string & output;
};

vector <StringReadPair> get_string_pairs (LastRun & that) {
	return vector <StringReadPair> {
		{"version", that.version},
		{"instance_id", that.instance_id},
		{"settings_update_status", that.settings_update_status},
	};
}

bool read_string (const json & j, const StringReadPair & read_pair) {
	const auto iter = j.find (read_pair.key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (! value.is_string ()) {
		return false;
	}

	read_pair.output = static_cast<std::string> (value);
	return true;
}

bool read_bool (const json & j, const string & key, LastRun & that) {
	const auto iter = j.find (key);
	if (iter == j.end ()) {
		return false;
	}
	
	const auto value = *iter;
	if (! value.is_boolean ()) {
		return false;
	}

	that.updated_from_usb = value.get<bool> ();
	return true;
}

void LastRun::write () {
	json j;
	
	const auto string_pairs = get_string_pairs (*this);
	
	for (const auto & pair: string_pairs) {
		j [pair.key] = pair.output;
	}
	
	// set the only bool value
	j ["updated_from_usb"] = this->updated_from_usb;
	
	const string s = j.dump ();
	
	const QString temp_name = filename + ".temp";
	
	{
		ofstream f;
		f.open (temp_name.toUtf8 ().toStdString (), ofstream::binary);
		
		f.write (s.data (), s.size ());
	}
	
	rename (
		temp_name.toUtf8 ().constData (),
		filename.toUtf8 ().constData ()
	);
}

void LastRun::read () {
	existed = false;
	
	const string s = readFile (filename).toStdString ();
	
	json j;
	try {
		j = json::parse (s);
	}
	catch (const nlohmann::json::exception &) {
		// Couldn't parse, maybe file doesn't exist or isn't valid JSON
		return;
	}
	
	if (! j.is_object ()) {
		return;
	}
	
	const auto string_pairs = get_string_pairs (*this);
	
	for (const auto & pair: string_pairs) {
		if (! read_string (j, pair)) {
			return;
		}
	}

	// get the only bool value
	if (! read_bool(j, "updated_from_usb", *this)) {
		return;
	}
	
	existed = true;
}

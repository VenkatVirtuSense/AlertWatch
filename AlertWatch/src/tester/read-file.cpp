#include "tester/read-file.h"

#include <fstream>
#include <iostream>

using namespace std;

string string_from_file (const string & fn) {
	ifstream f;
	f.open (fn, ifstream::binary);
	if (! f.is_open ()) {
		cerr << "Couldn't read " << fn << endl;
		return string ();
	}
	string s;
	f.seekg (0, ifstream::end);
	s.resize (f.tellg ());
	f.seekg (0, ifstream::beg);
	f.read (&s [0], s.size ());
	f.close ();
	
	return s;
}

void string_to_file (const string & fn, const string & s) {
	ofstream f;
	f.open (fn, ofstream::binary);
	f << s;
}

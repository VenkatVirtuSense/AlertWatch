#include "nonce.h"

#include <QFile>

#include "base64.h"

using namespace std;

// Stack Overflow said that storing binary in std::string is fine

string get_random_binary (size_t n) {
	string binary_bytes;
	binary_bytes.resize (n);
	
	QFile urandom ("/dev/urandom");
	if (! urandom.open (QFile::ReadOnly)) {
		throw string ("Can't open /dev/urandom, something is very wrong");
	}
	urandom.read ((char *)binary_bytes.data (), binary_bytes.size ());
	
	return binary_bytes;
}

// Good enough for now, but maybe not very fast
string make_random_nonce (size_t n) {
	const string binary_bytes = get_random_binary (n);
	
	string new_nonce;
	Base64::Encode (binary_bytes, &new_nonce);
	
	return new_nonce;
}

string make_random_nonce () {
	return make_random_nonce (16);
}

NonceList::NonceList (): 
	valid_nonces ()
{
	
}

string NonceList::make_new_nonce () {
	const auto new_nonce = make_random_nonce ();
	valid_nonces.push_back (new_nonce);
	
	while (valid_nonces.size () > 60) {
		valid_nonces.erase (valid_nonces.begin ());
	}
	
	return new_nonce;
}

bool NonceList::nonce_is_valid (const string & old_nonce) const {
	for (const auto & valid_nonce: valid_nonces) {
		if (old_nonce == valid_nonce) {
			return true;
		}
	}
	
	return false;
}

void NonceList::invalidate_all () {
	valid_nonces.clear ();
}

string NonceList::last_nonce () const {
	if (valid_nonces.empty ()) {
		return string ();
	}
	else {
		return valid_nonces [valid_nonces.size () - 1];
	}
}

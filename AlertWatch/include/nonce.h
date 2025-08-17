#pragma once

#include <string>
#include <queue>

std::string get_random_binary (size_t n);

// Make a nonce with n bytes of entropy
std::string make_random_nonce (size_t n);

// This is a specific thing used to prevent replay attacks from 
// an evil config server

struct NonceList {
	NonceList ();
	
	// Generate a new nonce that will be valid for 60 cycles
	// Old nonces will be dropped
	std::string make_new_nonce ();
	
	bool nonce_is_valid (const std::string & old_nonce) const;
	void invalidate_all ();
	
	std::string last_nonce () const;
	
private:
	std::vector <std::string> valid_nonces;
};

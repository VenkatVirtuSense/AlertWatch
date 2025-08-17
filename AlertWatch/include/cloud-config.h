#pragma once

#include <string>
#include <variant>
#include <vector>

// This is some alternate stuff I had planned for signed cloud config layers.
// I'm not sure when or if it will come back. -- Trish

namespace CloudConfig {
	using namespace std;
	
	// Structures are listed in reverse order 
	// so I won't have to do forward decls and boxing.
	
	// Once all the security is done, this is what we actually want to
	// apply.
	
	struct Edit {
		// Goes to "watchdog-config-cloud.json"
		string config_alertwatch;
		
		// Goes to VirtuAlert's cloud layer file
		string config_virtualert;
		
		// If true, we'll also restart VirtuAlert when applying this
		bool restart_virtualert;
	};
	
	// Inner layer of fail-safes. This is what will be serialized, 
	// ascii-armored, and signed, either on the server or on the signing app.
	
	struct EditProposal {
		Edit edit;
		
		// SHA256 hashes of the previous config strings. This is not a security
		// measure, it's only meant to prevent two edit transactions 
		// from colliding if the server is not able to prevent the collision.
		
		string old_hash_alertwatch;
		string old_hash_virtualert;
		
		// A random number that we (AlertWatch) published recently.
		// This is a security measure, it prevents replay attacks.
		
		string sensor_nonce;
		
		// Just in case we need it.
		
		int64_t unix_epoch;
	};
	
	// Per-cert permissions, in case we want those
	
	struct Permissions {
		bool cloud_config;
		bool updates;
	};
	
	// Certificate that lets us validate a signature by checking whether the
	// CA trusts the public key. This is similar to X.509 but with
	// extra Not Invented Here syndrome.
	
	struct Certificate {
		// e.g. "2020-11Nov-24"
		string version;
		
		// Unix epoch time, as from `date +%s`. e.g. 1606249410
		// not_before is captured when the CA creates the cert.
		// not_after is an expiration date.
		
		int64_t not_before;
		int64_t not_after;
		
		// Hex of the subject's public key.
		
		string public_key;
		
		// Untrusted human-readable name
		
		string display_name;
		
		Permissions permissions;
	};
	
	struct Signature {
		// Hex of the signer's public key
		
		string public_key;
		
		// Hex of the signature
		
		string sig_hex;
	};
	
	struct SignedCertificate {
		string cert_b64;
		vector <Signature> signatures;
	};
	
	enum class Error {
		NotJson,
		BadSchema,
		VersionUnknown,
		Other,
	};
	
	// New signed edit proposal. Similar to the old format but with certs.
	// Fields are listed in the order they should be validated in.
	
	struct SignedEditProposal {
		// e.g. "2020-11Nov-24"
		// Check this first, since it might affect other fields. Is it a
		// good idea to do crypto stuff in JSON? Of course not.
		
		string version;
		
		// Check this before the edit proposal or signatures.
		// If no cert is signed by a root CA who we trust,
		// then something is wrong, bail out.
		
		vector <SignedCertificate> certificates;
		
		// After we process the certs, we have a set of public keys we can
		// trust for just this transaction. Make sure one of them is in here.
		// If we don't trust any signatures, bail out.
		
		vector <Signature> signatures;
		
		// Base64 of the edit proposal. If we have a certified signature,
		// decode the base64 and verify the signature.
		
		string edit_proposal_b64;
	};
	
	typedef variant <Edit, Error> GetEditResult;
	
	// Look at a UTF-8 string and see if we can get an edit from it
	
	GetEditResult try_get_edit (const string & sep);
	
	int test ();
}

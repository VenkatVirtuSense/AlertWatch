#include "cloud-config.h"

#include <iomanip>
#include <iostream>
#include <optional>

#include "json.hpp"

namespace CloudConfig {

using namespace nlohmann;

bool operator == (const Edit & a, const Edit & b) {
	return 
		a.config_alertwatch == b.config_alertwatch &&
		a.config_virtualert == b.config_virtualert &&
		a.restart_virtualert == b.restart_virtualert
	;
}

bool operator != (const Edit & a, const Edit & b) {
	return ! (a == b);
}

ostream & operator << (ostream & o, const Edit & x) {
	o << "Edit (";
	
	o << setw (4) << json {
		{"config_alertwatch", x.config_alertwatch},
		{"config_virtualert", x.config_virtualert},
		{"restart_virtualert", x.restart_virtualert},
	};
	
	o << ")";
	
	return o;
}

void to_json (json & j, const EditProposal & x) {
	j = json {
		{"sensor_nonce", x.sensor_nonce},
		{"unix_epoch", x.unix_epoch},
		{"old_hash_alertwatch", x.old_hash_alertwatch},
		{"old_hash_virtualert", x.old_hash_virtualert},
		{"config_alertwatch", x.edit.config_alertwatch},
		{"config_virtualert", x.edit.config_virtualert},
		{"restart_virtualert", x.edit.restart_virtualert},
	};
}

void from_json (const json & j, EditProposal & x) {
	j.at ("sensor_nonce").get_to (x.sensor_nonce);
	j.at ("unix_epoch").get_to (x.unix_epoch);
	j.at ("old_hash_alertwatch").get_to (x.old_hash_alertwatch);
	j.at ("old_hash_virtualert").get_to (x.old_hash_virtualert);
	j.at ("config_alertwatch").get_to (x.edit.config_alertwatch);
	j.at ("config_virtualert").get_to (x.edit.config_virtualert);
	j.at ("restart_virtualert").get_to (x.edit.restart_virtualert);
}

void to_json (json & j, const Permissions & x) {
	j = json {
		{"cloud_config", x.cloud_config},
		{"updates", x.updates},
	};
}

void from_json (const json & j, Permissions & x) {
	j.at ("cloud_config").get_to (x.cloud_config);
	j.at ("updates").get_to (x.updates);
}

void to_json (json & j, const Certificate & x) {
	j = json {
		{"version", x.version},
		{"not_before", x.not_before},
		{"not_after", x.not_after},
		{"public_key", x.public_key},
		{"display_name", x.display_name},
		{"permissions", x.permissions},
	};
}

void from_json (const json & j, Certificate & x) {
	j.at ("version").get_to (x.version);
	j.at ("not_before").get_to (x.not_before);
	j.at ("not_after").get_to (x.not_after);
	j.at ("public_key").get_to (x.public_key);
	j.at ("display_name").get_to (x.display_name);
	j.at ("permissions").get_to (x.permissions);
}

void to_json (json & j, const Signature & x) {
	j = json {
		{"public_key", x.public_key},
		{"sig_hex", x.sig_hex},
	};
}

void from_json (const json & j, Signature & x) {
	j.at ("public_key").get_to (x.public_key);
	j.at ("sig_hex").get_to (x.sig_hex);
}

void to_json (json & j, const SignedCertificate & x) {
	j = json {
		{"cert_b64", x.cert_b64},
		{"signatures", x.signatures},
	};
}

void from_json (const json & j, SignedCertificate & x) {
	j.at ("cert_b64").get_to (x.cert_b64);
	j.at ("signatures").get_to (x.signatures);
}

void to_json (json & j, const SignedEditProposal & x) {
	j = json {
		{"version", x.version},
		{"certificates", x.certificates},
		{"signatures", x.signatures},
		{"edit_proposal_b64", x.edit_proposal_b64},
	};
}

void from_json (const json & j, SignedEditProposal & x) {
	j.at ("version").get_to (x.version);
	j.at ("certificates").get_to (x.certificates);
	j.at ("signatures").get_to (x.signatures);
	j.at ("edit_proposal_b64").get_to (x.edit_proposal_b64);
}

ostream & operator << (ostream & o, const Error & x) {
	o << "Error (";
	
	switch (x) {
		case Error::NotJson:
			o << "NotJson";
			break;
		case Error::BadSchema:
			o << "BadSchema";
			break;
		case Error::VersionUnknown:
			o << "VersionUnknown";
			break;
		case Error::Other:
			o << "Other";
			break;
		default:
			break;
	}
	
	o << ")";
	
	return o;
}

ostream & operator << (ostream & o, const GetEditResult & x) {
	std::visit ([&](auto && arg) {
		using T = std::decay_t <decltype (arg)>;
		
		if constexpr (std::is_same_v <T, Edit>) {
			o << arg;
		}
		else if constexpr (std::is_same_v <T, Error>) {
			o << arg;
		}
	}, x);
	
	return o;
}

GetEditResult try_get_edit (const string & s) 
{
	json j;
	try {
		j = json::parse (s);
	}
	catch (const json::exception &) {
		return Error::NotJson;
	}
	
	SignedEditProposal sep;
	try {
		from_json (j, sep);
	}
	catch (const json::exception &) {
		return Error::BadSchema;
	}
	
	if (sep.version == "2020-11Nov-24") {
		// Good
	}
	else {
		return Error::VersionUnknown;
	}
	
	return Error::Other;
}

int test () {
	struct TestCase {
		string input;
		GetEditResult expected;
	};
	
	const vector <TestCase> test_cases {
		{"", Error::NotJson},
		{"[]", Error::BadSchema},
		{"{\"certificates\":[{\"cert_b64\":\"badbase64\",\"signatures\":[{\"public_key\":\"badc0de\",\"sig_hex\":\"badc0de\"}]}],\"edit_proposal_b64\":\"badbase64\",\"signatures\":[{\"public_key\":\"badc0de\",\"sig_hex\":\"badc0de\"}],\"version\":\"1990-01-01\"}", Error::VersionUnknown},
		{"{\"certificates\":[{\"cert_b64\":\"badbase64\",\"signatures\":[{\"public_key\":\"badc0de\",\"sig_hex\":\"badc0de\"}]}],\"edit_proposal_b64\":\"badbase64\",\"signatures\":[{\"public_key\":\"badc0de\",\"sig_hex\":\"badc0de\"}],\"version\":\"2020-11Nov-24\"}", Error::Other},
	};
	
	for (const auto & test_case: test_cases) {
		const auto actual = try_get_edit (test_case.input);
		
		if (actual != test_case.expected) {
			cerr << "Input: `" << test_case.input << "`" << endl;
			cerr << "Expected: " << test_case.expected << endl;
			cerr << "Actual: " << actual << endl;
			
			cerr << "Failed" << endl;
			return 1;
		}
	}
	
	return 0;
}

}

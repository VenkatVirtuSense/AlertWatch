#pragma once

#include <string>

#include <QByteArray>

#include "nonce.h"

// State that Watchdog needs for cloud config

struct CloudConfigState {
	// Keeps track of which nonces have been published to the server recently.
	// We can use nonces to protect against replay attacks, but right now
	// they are disabled.
	NonceList nonces;
	
	// Only try to verify and apply a config change when the bytes change
	std::string last_received;
	std::string last_applied;
	
	std::string last_received_hash;
	std::string last_applied_hash;

	// used to determine if need to ignore update from USB
	bool connected_to_acs = false;
};

std::string to_base64 (const std::string & s);

int cloud_config_test ();

#pragma once

#include <memory>
#include <optional>
#include <stdint.h>
#include <string>

#include <QByteArray>

#include "CurlEasy.h"
#include "json.hpp"

class WatchdogConfig;

// Responsible for loading, saving, rotating, generating API keys

class ApiKeyManager {
public:
	explicit ApiKeyManager (const WatchdogConfig &, QByteArray machine_id);
	~ApiKeyManager ();
	
	void tick (const WatchdogConfig &, int64_t t);
	
	std::string get_key (const WatchdogConfig &) const;
	
private:
	// Have to keep this around so we can maintain keys for multiple servers
	// TODO: Document schema, maybe make a struct?
	
	nlohmann::json keyring;
	
	// Considered null if empty
	// If not null, a rotate is in flight - We only set this when starting
	// a rotate request, and we commit or trahs it as soon as it returns.
	
	std::string new_key;
	
	CurlEasy revoke_req;
	CurlEasy rotate_req;
	
	bool revoke_in_flight;
	
	std::optional <int64_t> revoke_needed_at;
	
	QByteArray machine_id;
	
	void load_key (const std::string & config_https_endpoint);
	
	void revoked_ok ();
	void revoked_err ();
	
	void rotated_ok (const WatchdogConfig &, int64_t t);
	void rotated_err ();
	
	bool rotate_in_flight () const;
	
	// Seconds since epoch
	
	static int64_t epoch_now ();
};

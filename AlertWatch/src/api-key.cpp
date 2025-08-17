#include "api-key.h"

#include <stdio.h>

#include <utility>

#include <QDateTime>
#include <QDebug>
#include <QFile>

#include "nonce.h"
#include "utils.h"
#include "watchdog-config.h"

using json = nlohmann::json;
using namespace std;

ApiKeyManager::ApiKeyManager (const WatchdogConfig & c, QByteArray machine_id):
	new_key (),
	revoke_in_flight (false),
	revoke_needed_at (0),
	machine_id (machine_id)
{
	load_key (c.config_https_endpoint.toUtf8 ().toStdString ());
}

ApiKeyManager::~ApiKeyManager () {
	
}

void ApiKeyManager::tick (const WatchdogConfig & c, int64_t t) {
	const bool show_debug = c.show_key_debug;
	const auto config_https_endpoint = c.config_https_endpoint.toUtf8 ().toStdString ();
	
	string old_key ("0000");
	int64_t last_key_rotation = 0;
	
	{
		const auto servers = keyring ["servers"];
		if (servers.contains (config_https_endpoint)) {
			const auto server = servers [config_https_endpoint];
			old_key = server["key"].get<std::string> ();
			last_key_rotation = server ["last_key_rotation"];
		}
	}
	
	if (show_debug) {
		qDebug() << "ApiKeyManager tick";
	}
	
	// Check revoke response
	
	if (revoke_in_flight) {
		if (! revoke_req.isRunning ()) {
			revoke_in_flight = false;
			const auto rc = revoke_req.result ();
			if (rc != CURLE_OK) {
				if (show_debug) {
					qDebug() << "Curl error" << rc;
				}
				revoked_err ();
			}
			else {
				long code = 0;
				revoke_req.get (CURLINFO_RESPONSE_CODE, &code);
				
				if (code == 200) {
					if (show_debug) {
						qDebug() << "Revoked OK";
					}
					revoked_ok ();
				}
				else {
					if (show_debug) {
						qDebug() << "Revoked err" << code;
					}
					revoked_err ();
				}
			}
		}
	}
	
	// Start a new revoke if needed
	
	bool should_start_revoke = false;
	
	if (! revoke_in_flight && new_key.empty ()) {
		if (const auto at = revoke_needed_at) {
			if (t >= *at) {
				should_start_revoke = true;
			}
		}
	}
	
	if (should_start_revoke) {
		revoke_in_flight = true;
		
		const string url (config_https_endpoint + "/keys/revoke");
		
		revoke_req.setHttpHeaderRaw ("X-MachineId", machine_id);
		revoke_req.setHttpHeaderRaw ("X-ApiKey", QByteArray::fromStdString (old_key));
		
		revoke_req.set (CURLOPT_URL, url.c_str ());
		revoke_req.set (CURLOPT_POST, 1);
		revoke_req.set (CURLOPT_TIMEOUT, 10);
		revoke_req.set (CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
		revoke_req.set (CURLOPT_POSTFIELDSIZE, 0);
		revoke_req.set (CURLOPT_COPYPOSTFIELDS, nullptr);
		
		revoke_req.perform ();
		
		if (show_debug) {
			qDebug() << "Revoking...";
		}
	}
	
	// If our key isn't expired, yield
	
	const auto now = epoch_now ();
	
	if (now - last_key_rotation < c.key_expiring_seconds) {
		// Key is not expired, nothing else to do
		
		return;
	}
	
	// Check rotate response
	
	if (rotate_in_flight ()) {
		if (! rotate_req.isRunning ()) {
			const auto rc = rotate_req.result ();
			if (rc != CURLE_OK) {
				if (show_debug) {
					qDebug() << "Curl error" << rc;
				}
				rotated_err ();
			}
			else {
				long code = 0;
				rotate_req.get (CURLINFO_RESPONSE_CODE, &code);
				
				if (code == 200) {
					if (show_debug) {
						qDebug() << "Rotated OK";
					}
					rotated_ok (c, t);
				}
				else {
					if (show_debug) {
						qDebug() << "Rotated err" << code;
					}
					rotated_err ();
				}
			}
		}
	}
	else if (! revoke_in_flight) {
		// Generate a new key
		// 32 bytes / 256 bits should be enough
		
		const auto bytes = get_random_binary (32);
		const auto hex = QByteArray::fromStdString (bytes).toHex ();
		
		new_key = hex.toStdString ();
		
		// Start a Rotate request
		
		const string url (config_https_endpoint + "/keys/rotate");
		
		rotate_req.setHttpHeaderRaw ("X-MachineId", machine_id);
		rotate_req.setHttpHeaderRaw ("X-ApiKey", QByteArray::fromStdString (old_key));
		rotate_req.setHttpHeaderRaw ("X-ApiKeyNew", hex);
		
		rotate_req.set (CURLOPT_URL, url.c_str ());
		rotate_req.set (CURLOPT_POST, 1);
		rotate_req.set (CURLOPT_TIMEOUT, 10);
		rotate_req.set (CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
		rotate_req.set (CURLOPT_POSTFIELDSIZE, 0);
		rotate_req.set (CURLOPT_COPYPOSTFIELDS, nullptr);
		
		rotate_req.perform ();
		
		if (show_debug) {
			qDebug() << "Rotating...";
		}
	}
}

string ApiKeyManager::get_key (const WatchdogConfig & c) const {
	const auto config_https_endpoint = c.config_https_endpoint.toUtf8 ().toStdString ();
	
	string old_key ("0000");
	
	{
		const auto servers = keyring ["servers"];
		if (servers.contains (config_https_endpoint)) {
			const auto server = servers [config_https_endpoint];
			old_key = server["key"].get<std::string> ();
		}
	}
	
	return old_key;
}

void ApiKeyManager::load_key (const string & config_https_endpoint) {
	const auto s = readFileToStdString ("rotating-config-key.json");
	
	if (s.empty ()) {
		keyring = {
			{"version", 1},
			{"servers", {
				{config_https_endpoint, {
					{"key", "baaaaaad"},
					{"last_key_rotation", 0},
				}},
			}},
		};
	}
	else {
		const json j = json::parse (s);
		const int64_t version = j ["version"];
		
		// Upgrade version here
		
		keyring = j;
	}
}

bool ApiKeyManager::rotate_in_flight () const {
	return ! new_key.empty ();
}

void ApiKeyManager::revoked_ok () {
	revoke_needed_at = std::nullopt;
}

void ApiKeyManager::revoked_err () {
	
}

void ApiKeyManager::rotated_ok (const WatchdogConfig & c, int64_t t) {
	if (new_key.empty ()) {
		return;
	}
	
	const auto config_https_endpoint = c.config_https_endpoint.toUtf8 ().toStdString ();
	
	// Commit new key
	const auto now = epoch_now ();
	
	keyring ["servers"][config_https_endpoint] = {
		{"last_key_rotation", now},
		{"key", new_key},
	};
	
	const auto s = keyring.dump ();
	
	{
		QFile f ("rotating-config-key.json.temp");
		f.open (QFile::WriteOnly);
		
		f.write (QByteArray::fromStdString (s));
		f.write ("\n");
	}
	
	rename ("rotating-config-key.json.temp", "rotating-config-key.json");
	
	// Load it back from disk
	
	load_key (config_https_endpoint);
	new_key = "";
	
	revoke_needed_at = t + c.key_rotate_grace_seconds * 1000;
}

void ApiKeyManager::rotated_err () {
	new_key = "";
}

int64_t ApiKeyManager::epoch_now () {
	return QDateTime::currentDateTimeUtc ().toMSecsSinceEpoch () / 1000;
}

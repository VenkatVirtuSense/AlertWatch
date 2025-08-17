#include "wifi-config.h"

#include "json-utils.h"

using namespace nlohmann;

namespace Wifi {

NetworkList::NetworkList (const std::string & jsonText) {
	parseResult = load_from_text (jsonText);
}

/*

# `wifi.json` syntax example

2 networks with WPA passwords.
AlertWatch will rotate between the networks, trying each one in turn.

```json
{
	"networks": [
		{
			"ssid": "Some customer wifi",
			"password": "Some customer password"
		},
		{
			"ssid": "Some VST wifi",
			"password": "Some VST password"
		}
	]
}
```

A network with no password and no encryption

```json
{
	"networks": [
		{
			"ssid": "Some customer wifi"
		}
	]
}
```

The iOS and Android Wi-Fi QR specs just leave out the password and auth type
for nopass networks, so I copied that style
https://github.com/zxing/zxing/wiki/Barcode-Contents#wi-fi-network-config-android-ios-11

*/

ConfigParseResult NetworkList::load_from_text (const std::string & jsonText) {
	ConfigParseResult rc;
	bool valid_so_far = true;
	if (jsonText.size () == 0) {
		return rc;
	}
	
	json j;
	try {
		// Every call to json::parse should be inside a try-catch block
		j = json::parse (jsonText);
	}
	catch (const json::exception &) {
		rc.errors.push_back ("JSON is invalid");
		return rc;
	}
	
	if (! j.is_object ()) {
		return rc;
	}
	
	const auto networks_iter = j.find ("networks");
	if (networks_iter == j.end ()) {
		valid_so_far = false;
		rc.errors.push_back ("Root object should have 'networks' key");
	}
	else {
		const auto networks = *networks_iter;
		if (! networks.is_array ()) {
			valid_so_far = false;
			rc.errors.push_back ("'networks' should be an array");
		}
		else {
			for (size_t i = 0; i < networks.size (); i++) {
				const auto & j = networks [i];
				NetworkConfig network;
				
				if (! readStdString (j, "ssid", network.ssid)) {
					valid_so_far = false;
					rc.errors.push_back ("`ssid` missing or invalid");
					continue;
				}
				
				if (! readStdString (j, "password", network.password)) {
					// Treat it as an un-encrypted network with no password
				}
				
				this->networks.push_back (network);
			}
		}
	}
	
	rc.valid = valid_so_far;
	return rc;
}

bool NetworkConfig::operator == (const NetworkConfig & o) const {
	return
	ssid == o.ssid &&
	password == o.password;
}

}

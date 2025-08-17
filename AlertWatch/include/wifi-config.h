#pragma once

#include <vector>

#include "config-parse-result.h"

namespace Wifi {

using std::string;
using std::vector;

struct NetworkConfig {
	string ssid;
	string password;
	
	bool operator == (const NetworkConfig &) const;
};

struct WifiLayers {
	string local;
	string qr;
};

class NetworkList {
public:
	ConfigParseResult parseResult;
	
	vector <NetworkConfig> networks;
	
	NetworkList (const string & jsonText);
	
private:
	ConfigParseResult load_from_text (const string & jsonText);
};

struct Config {
	QString wifi_exe = "installed-version/AlertWatch/connect-to-wifi.bash";
	int32_t wifi_timeout = 25000;
	bool show_wifi_debug = false;
	bool enable_auto_wifi_rescan = true;
};

struct TickArgs {
	bool try_to_connect_wifi = false;
	Config config;
	int64_t now = 0;
};

}

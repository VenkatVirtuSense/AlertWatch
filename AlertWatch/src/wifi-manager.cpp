#include "wifi-manager.h"

#include <iostream>
#include <optional>
#include <QDebug>

#include "Tracy.hpp"

#include "network.h"
#include "utils.h"
#include "wifi-config.h"

namespace Wifi {

using namespace std;

/*

Decision inputs:

- Injected monotonic time
- Watchdog wants to connect to wifi
- Config struct


Decision outputs:

- Do nothing
- Stop Wifi process
- Start Wifi process

*/

struct DecisionInput {
	TickArgs args;
	bool script_running = false;
	WifiLayers config_layers;
	size_t nextWifiNetworkToTry = 0;
	int64_t wifi_launch_time = 0;
};

vector <NetworkConfig> parse_jsons (const WifiLayers & config_layers) {
	const NetworkList wc_local (config_layers.local);
	const NetworkList wc_qr (config_layers.qr);
	
	vector <NetworkConfig> networks;
	if (wc_local.parseResult.valid) {
		for (const auto network: wc_local.networks) {
			networks.push_back (network);
		}
	}
	if (wc_qr.parseResult.valid) {
		for (const auto network: wc_qr.networks) {
			networks.push_back (network);
		}
	}
	
	return networks;
}

DecisionOutput decide (const DecisionInput & input) {
	const auto & args = input.args;
	DecisionOutput output;
	output.nextWifiNetworkToTry = input.nextWifiNetworkToTry;
	
	// Branches are marked with their original line numbers as an experiment
	// in manual branch coverage checking
	
	if (args.try_to_connect_wifi) {
		if (! input.script_running) {
			const auto networks = parse_jsons (input.config_layers);
			
			if (networks.size () >= 1) {
				// L73
				const auto nextWifiNetworkToTry = input.nextWifiNetworkToTry % networks.size ();
				
				output.start_script = networks [nextWifiNetworkToTry];
				output.nextWifiNetworkToTry = (nextWifiNetworkToTry + 1) % networks.size ();
			}
			else {
				// L80
			}
		}
		else {
			if (args.now - input.wifi_launch_time >= args.config.wifi_timeout) {
				// L85
				output.stop_script_timed_out = true;
			}
			else {
				// L89
			}
		}
	}
	else {
		if (input.script_running) {
			// L95
			output.stop_script_success = true;
		}
		else {
			// L99
		}
	}
	
	return output;
}

DecisionOutput decide_2 (const DecisionInput & input) {
	DecisionOutput output;
	output.nextWifiNetworkToTry = input.nextWifiNetworkToTry;
	
	if (! input.args.try_to_connect_wifi) {
		// L95, L99
		output.stop_script_success = input.script_running;
		return output;
	}
	
	if (input.script_running) {
		// L85, L89
		output.stop_script_timed_out = input.args.now >= input.wifi_launch_time + input.args.config.wifi_timeout;
		return output;
	}
	
	const auto networks = parse_jsons (input.config_layers);
	
	if (networks.empty ()) {
		// L80
		return output;
	}
	
	// L73
	
	const auto nextWifiNetworkToTry = input.nextWifiNetworkToTry % networks.size ();
	
	output.start_script = networks [nextWifiNetworkToTry];
	output.nextWifiNetworkToTry = (nextWifiNetworkToTry + 1) % networks.size ();
	
	return output;
}

Manager::Manager (
	IoThread & input_io_thread, const DayLogger & wifi_logger
) : nextWifiNetworkToTry (0),
	wifi_launch_time (-1),
	last_network_config (),
	connect_count (0),
	io_thread (input_io_thread),
	logger(wifi_logger)
{
	connect(&wifi_process, SIGNAL(finished(int, QProcess::ExitStatus)), this, SLOT(wifi_process_finished(int, QProcess::ExitStatus)));
	connect(&m_network_manager, &QNetworkConfigurationManager::onlineStateChanged, this, &Manager::networkOnlineStateChanged);
}

void Manager::wifi_process_finished(int rc, QProcess::ExitStatus) {
	if (rc == 1) {
		log_nmcli_output();
	}
	last_ssid.clear();
}

void Manager::networkOnlineStateChanged(bool is_online) {
	if (is_online) {
		string nmcli_active_wifi_output_str = "NULL";
		const auto nmcli_active_wifi_output = get_nmcli_active_wifi();
		if (nmcli_active_wifi_output.has_value()) {
			nmcli_active_wifi_output_str = nmcli_active_wifi_output.value().toStdString();
			nmcli_active_wifi_output_str.erase(remove_if(nmcli_active_wifi_output_str.begin(), nmcli_active_wifi_output_str.end(), Utils::isWhitespace()), nmcli_active_wifi_output_str.end());
		}
		logger.line(io_thread, "VLXEDF7W WiFi CONNECTED " + nmcli_active_wifi_output_str);
	} else {
		logger.line(io_thread, "VLXEDF7W WiFi DISCONNECTED");
	}
}

int32_t Manager::get_connect_count () const {
	return connect_count;
}

DecisionOutput Manager::tick (const TickArgs & args, const WifiLayers & newWifiConfig) {
	ZoneScoped;
	
	const bool show_wifi_debug = args.config.show_wifi_debug;
	
	bool reloadedConfig = false;
	
	if (newWifiConfig.local != last_network_config.local) {
		reloadedConfig = true;
	}
	if (newWifiConfig.qr != last_network_config.qr) {
		reloadedConfig = true;
	}
	
	if (reloadedConfig) {
		last_network_config = newWifiConfig;
		nextWifiNetworkToTry = 0;
		
		if (show_wifi_debug) {
			qDebug() << "Reloaded WiFi config from SD card";
		}
	}
	
	const auto decision = decide (DecisionInput {
		args,
		wifi_process.state () != QProcess::NotRunning,
		newWifiConfig,
		nextWifiNetworkToTry,
		wifi_launch_time,
	});
	
	if (decision.start_script) {
		const auto network = *decision.start_script;
		const QStringList a = {
			QString::fromStdString (network.ssid),
			QString::fromStdString (network.password),
			args.config.enable_auto_wifi_rescan ? "true" : "false",
		};
		
		if (show_wifi_debug) {
			cerr << "Trying to connect to WiFi network (" << nextWifiNetworkToTry << ") " << network.ssid << endl;
		}
		last_ssid = network.ssid;
		
		if (show_wifi_debug) {
			wifi_process.setProcessChannelMode (QProcess::ForwardedChannels);
		}
		connect_count += 1;
		wifi_process.start (args.config.wifi_exe, a);
		if (! show_wifi_debug) {
			wifi_process.closeReadChannel (QProcess::StandardError);
			wifi_process.closeReadChannel (QProcess::StandardOutput);
		}
		
		wifi_launch_time = args.now;
	}
	else if (decision.stop_script_timed_out) {
		if (show_wifi_debug) {
			qDebug() << "WiFi script timed out, stopping.";
		}
		wifi_process.kill ();
	}
	else if (decision.stop_script_success) {
		if (show_wifi_debug) {
			qDebug() << "Got WiFi back, stopping WiFi script.";
		}
		wifi_process.kill ();
	}
	
	nextWifiNetworkToTry = decision.nextWifiNetworkToTry;
	
	return decision;
}

void Manager::log_nmcli_output() {
	const auto nmcli_wifi_list_output = get_nmcli_wifi_list();
	if (nmcli_wifi_list_output.has_value()) {
		logger.line(io_thread, "PNUYBOCP WiFi Script Result:\n" + nmcli_wifi_list_output.value().toStdString());
	}
}

optional<QString> Manager::get_nmcli_wifi_list() {
	QProcess p;
	p.start("bash", QStringList {"-c", "nmcli device wifi list | grep " + QString::fromStdString(last_ssid),});
	if (! p.waitForFinished (5000)) {
		return nullopt;
	}
	return p.readAllStandardOutput();
}

optional<QString> Manager::get_nmcli_active_wifi() {
	QProcess p;
	p.start("bash", QStringList {"-c", "nmcli -t -f active,ssid,bssid,signal device wifi | grep yes"});
	if (! p.waitForFinished (5000)) {
		return nullopt;
	}
	return p.readAllStandardOutput();
}

bool DecisionOutput::operator == (const DecisionOutput & o) const {
	return
	stop_script_timed_out == o.stop_script_timed_out &&
	stop_script_success == o.stop_script_success &&
	start_script == o.start_script &&
	nextWifiNetworkToTry == o.nextWifiNetworkToTry;
}

bool DecisionOutput::operator != (const DecisionOutput & o) const {
	return ! (*this == o);
}

int test_network_parse () {
	WifiLayers input;
	
	if (parse_jsons (input) != vector <NetworkConfig> {}) {
		cerr << "Failed 1" << endl;
		return 1;
	}
	
	input.qr = "lol this isn't valid JSON at all";
	
	if (parse_jsons (input) != vector <NetworkConfig> {}) {
		cerr << "Failed 2" << endl;
		return 1;
	}
	
	// See wifi-config.cpp for human-readable wifi.json examples
	
	input.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid\", \"password\": \"customer-password\" } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid",
			"customer-password",
		},
	}) {
		cerr << "Failed 3" << endl;
		return 1;
	}
	
	input.local = "{ \"networks\": [ { \"ssid\": \"customer-ssid-1\", \"password\": \"customer-password-1\" } ] }";
	input.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid-2\", \"password\": \"customer-password-2\" } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid-1",
			"customer-password-1",
		},
		NetworkConfig {
			"customer-ssid-2",
			"customer-password-2",
		},
	}) {
		cerr << "Failed 4" << endl;
		return 1;
	}
	
	input.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid-2\" } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid-1",
			"customer-password-1",
		},
		NetworkConfig {
			"customer-ssid-2",
			"",
		},
	}) {
		cerr << "Failed 5" << endl;
		return 1;
	}
	
	input.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid-2\", \"password\": \"\" } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid-1",
			"customer-password-1",
		},
		NetworkConfig {
			"customer-ssid-2",
			"",
		},
	}) {
		cerr << "Failed 6" << endl;
		return 1;
	}
	
	input.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid-2\", \"password\": null } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid-1",
			"customer-password-1",
		},
		NetworkConfig {
			"customer-ssid-2",
			"",
		},
	}) {
		cerr << "Failed 7" << endl;
		return 1;
	}
	
	input.qr = "{ \"networks\": [ { \"password\": \"customer-password-2\" } ] }";
	
	if (parse_jsons (input) != vector <NetworkConfig> {
		NetworkConfig {
			"customer-ssid-1",
			"customer-password-1",
		},
	}) 
	{
		cerr << "Failed 8" << endl;
		return 1;
	}
	
	return 0;
}

struct WifiTestCase {
	string id;
	DecisionInput input;
	DecisionOutput expected;
};

int test_wifi_decide () {
	DecisionInput input;
	input.config_layers.local = "{ \"networks\": [ { \"ssid\": \"customer-ssid1\", \"password\": \"customer-password1\" } ] }";
	input.config_layers.qr = "{ \"networks\": [ { \"ssid\": \"customer-ssid2\", \"password\": \"customer-password2\" } ] }";
	input.args.config.wifi_timeout = 25000;
	auto output = decide (input);
	
	// Set up test cases in a vector and then iterate over them, so we can
	// de-duplicate a little.
	vector <WifiTestCase> test_cases;
	
	// Do a few manual tests that should cover each branch
	
	// L99
	test_cases.push_back (WifiTestCase {
		"1",
		input,
		DecisionOutput {
			false,
			false,
			nullopt,
			0,
		},
	});
	
	// L95
	input.script_running = true;
	
	test_cases.push_back (WifiTestCase {
		"2",
		input,
		DecisionOutput {
			false,
			true,
			nullopt,
			0,
		},
	});
	
	// L89
	input.args.try_to_connect_wifi = true;
	
	test_cases.push_back (WifiTestCase {
		"3",
		input,
		DecisionOutput {
			false,
			false,
			nullopt,
			0,
		},
	});
	
	// L85
	input.args.now = 25000;
	
	test_cases.push_back (WifiTestCase {
		"4",
		input,
		DecisionOutput {
			true,
			false,
			nullopt,
			0,
		},
	});
	
	// L73
	input.script_running = false;
	
	test_cases.push_back (WifiTestCase {
		"5",
		input,
		DecisionOutput {
			false,
			false,
			NetworkConfig {
				"customer-ssid1",
				"customer-password1",
			},
			1,
		},
	});
	
	// L73
	input.nextWifiNetworkToTry = 1;
	
	test_cases.push_back (WifiTestCase {
		"6",
		input,
		DecisionOutput {
			false,
			false,
			NetworkConfig {
				"customer-ssid2",
				"customer-password2",
			},
			0,
		},
	});
	
	// L73
	input.config_layers.local = "";
	
	test_cases.push_back (WifiTestCase {
		"7",
		input,
		DecisionOutput {
			false,
			false,
			NetworkConfig {
				"customer-ssid2",
				"customer-password2",
			},
			0,
		},
	});
	
	// L80
	input.nextWifiNetworkToTry = 0;
	input.config_layers.qr = "";
	
	test_cases.push_back (WifiTestCase {
		"8",
		input,
		DecisionOutput {
			false,
			false,
			nullopt,
			0,
		},
	});
	
	bool failed_any = false;
	
	for (const auto & tc: test_cases) {
		{
			const auto actual = decide (tc.input);
			if (actual != tc.expected) {
				cerr << "Failed " << tc.id << " with `decide`" << endl;
				failed_any = true;
			}
		}
		{
			const auto actual = decide_2 (tc.input);
			if (actual != tc.expected) {
				cerr << "Failed " << tc.id << " with `decide_2`" << endl;
				failed_any = true;
			}
		}
	}
	
	if (failed_any) {
		return 1;
	}
	else {
		return 0;
	}
}

int test () {
	if (0 != test_network_parse ()) {
		cerr << "test_network_parse" << endl;
		return 1;
	}
	
	if (0 != test_wifi_decide ()) {
		cerr << "test_wifi_decide failed" << endl;
		return 1;
	}
	
	return 0;
}

}

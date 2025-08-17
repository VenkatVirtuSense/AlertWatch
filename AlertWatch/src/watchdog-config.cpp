#include "watchdog-config.h"

#include <iostream>
#include <sstream>
#include <fstream>

#include <QDebug>
#include <QFile>
#include <QProcess>
#include <filesystem>

#include <vector>

#include "logger.h"
#include "json-utils.h"
#include "utils.h"

using namespace nlohmann;
using namespace std;
namespace fs = std::filesystem;

bool handle_sensor_ready_event (
	SensorResetCaution c,
	bool b,
	SensorReadyEvent e
) {
	switch (c) {
		case SensorResetCaution::Never:
			return true;
		case SensorResetCaution::Always:
			return false;
		case SensorResetCaution::C50:
			if (e == SensorReadyEvent::VirtuAlertFinished) {
				return false;
			}
			else {
				return b;
			}
		default:
			return b;
	}
}

struct StringReadPair {
	string key;
	QString & output;
};

struct I32ReadPair {
	string key;
	int32_t & output;
};

struct BoolReadPair {
	string key;
	bool & output;
};

struct AllReadPairs {
	vector <StringReadPair> strings;
	vector <I32ReadPair> i32s;
	vector <BoolReadPair> bools;
};

AllReadPairs get_key_value_pairs (WatchdogConfig & cfg) {
	return AllReadPairs {
		{
			// Source for the versioned dynamic settings file
			{"dynamic_settings_source", cfg.dynamic_settings_source},
			
			// AlertWatch will get the dynamic settings from the notifications 
			// server and write them as XML here. VirtuAlert will read them on 
			// launch and every few seconds while running.
			{"dynamic_settings_filename", cfg.dynamic_settings_filename},
			
			// Same but for the config server
			{"dynamic_settings_config_filename", cfg.dynamic_settings_config_filename},
			
			// The absolute or relative path where Alert will write its
			// heartbeat
			{"heartbeat_filename", cfg.heartbeat_filename},
			
			// Absolute URL to forward heartbeats to
			{"heartbeat_https_endpoint", cfg.heartbeat_https_endpoint},

			// Absolute URL to forward healthcheck heartbeats to
			{"heartbeat_healthcheck_endpoint", cfg.heartbeat_healthcheck_endpoint},
			
			// If the current date is older than this, then our system
			// clock is wrong and we have to wait for NTP to fix it.
			{"minimum_date", cfg.minimum_date},
			
			// Absolute or relative path to the VstAlert executable
			{"vst_alert_exe", cfg.vst_alert_exe},
			
			// DISPLAY environment variable used when starting Alert
			{"vst_alert_display", cfg.vst_alert_display},
			
			// Serial number of sensor
			{"serial_number", cfg.serial_number},
			
			// A program to execute when the Bluetooth numpad is connected
			// e.g., a program that will disconnect the numpad from Xorg
			// so that Alert has exclusive access to it.
			{"numpad_connected_hook", cfg.numpad_connected_hook},
			
			// URL of the file path or HTTPS server to pull update tabralls
			// from
			{"updater_repo", cfg.updater_repo},
			
			// HTTP basic auth username and password in the "user:pass"
			// format that Curl's CLI accepts.
			{"updater_creds", cfg.updater_creds},
			
			{"config_https_endpoint_2", cfg.config_https_endpoint},
			
			{"sdcard_data_path", cfg.sdcard_data_path},
			{"sdcard_config_path", cfg.sdcard_config_path},
			{"wifi_exe", cfg.wifi.wifi_exe},
			{"keyring_filename", cfg.keyring_filename},
			{"delta_log_path", cfg.delta_log_path},
			
			{"dynamic_settings_expiring_filename", cfg.dynamic_settings_expiring_filename},
			
			{"chromium_data_dir", cfg.chromium_subprocess.data_dir},
			{"chromium_idle_url", cfg.chromium_subprocess.idle_url},
			
			{"remote_config", cfg.remote_config},
			
			{"sdcard_data_path", cfg.log_deleter.sd_path},
			
			{"sensor_reset_caution", cfg.sensor_reset_caution},
			{"ptth_exe", cfg.ptth_exe},
			
			{"ssh_authorized_keys_file", cfg.ssh_authorized_keys_file},
			{"local_timezone", cfg.local_timezone},
			{"ntp_servers", cfg.ntp_servers},
			
			{"updater_throttle", cfg.updater_throttle},
			
			{"system_reboot", cfg.system_reboot},
			{"system_reboot_sd_read_only", cfg.system_reboot_sd_read_only},
			{"power_cycle_from_ACS", cfg.power_cycle_from_ACS},
			{"enable_fsck_at_reboot", cfg.enable_fsck_at_reboot},
			{"enable_hdmi_emulator", cfg.enable_hdmi_emulator},
			{"swap_memory_size", cfg.swap_memory_size},
			
			{"trust_certs", cfg.trust_certs},
			
			{"ptth_quic_cert_url", cfg.ptth_quic_cert_url},
			{"ptth_quic_relay_addr", cfg.ptth_quic_relay_addr},
		},
		{
			{"chromium_idle_delay_ms", cfg.chromium_subprocess.idle_delay_ms},
			{"chromium_start_delay_ms", cfg.chromium_subprocess.start_delay_ms},
			{"chromium_stop_delay_ms", cfg.chromium_subprocess.stop_delay_ms},
			
			// How often to send the main server heartbeat, in milliseconds
			// Only loaded when AlertWatch starts
			{"heartbeat_interval", cfg.heartbeat_interval},
			
			// How long to wait for the first heartbeat when starting
			// Alert
			{"vst_alert_start_timeout", cfg.vst_alert_start_timeout},

			// How long to wait for the Alert process to stop when
			// stopping Alert
			{"vst_alert_stop_timeout", cfg.vst_alert_stop_timeout},
			
			// How long to wait before restarting Alert if we got a heartbeat
			// but then lost it later
			{"vst_alert_heartbeat_timeout", cfg.vst_alert_heartbeat_timeout},
			
			// How long AlertWatch will wait for the server to reply before
			// aborting the network request and starting a new one.
			{"heartbeat_reply_timeout", cfg.heartbeat_reply_timeout},
			
			// How long AlertWatch will let the updater run before giving up 
			// and restarting it. This should be long enough to cover any
			// possible time required to download, verify, and unpack
			// the update. Maybe an hour.
			{"updater_timeout", cfg.updater_timeout},
			
			// How long AlertWatch waits between launches of the updater,
			// if the updater keeps failing. The updater can fail because
			// of issues like: 
			//  Network outage
			//  Download server not responding
			//  Package signature invalid
			//  Out of disk space
			{"updater_relaunch_period", cfg.updater_relaunch_period},
			
			{"config_interval", cfg.config_interval},
			{"config_timeout", cfg.config_timeout},
			
			{"update_poll_interval", cfg.update_poll_interval},
			
			// The minimum time that must elapse between consecutive launches of
			// Alert. This is so we won't continuously try to launch it if it's
			// crashing very early in its launch process. (Such as, if the camera
			// file is missing)
			{"vst_alert_relaunch_period", cfg.vst_alert_relaunch_period},
			
			// If we don't get any replies to our heartbeats for this amount of time,
			// we try to reconnect the WiFi.
			{"heartbeat_wifi_trigger_interval", cfg.heartbeat_wifi_trigger_interval},
			
			{"wifi_timeout", cfg.wifi.wifi_timeout},
			
			{"dynamic_settings_expiring_time", cfg.dynamic_settings_expiring_time},
			
			{"key_expiring_seconds", cfg.key_expiring_seconds},
			{"key_rotate_grace_seconds", cfg.key_rotate_grace_seconds},
			
			{"log_limit_high_mib", cfg.log_deleter.limit_high_mib},
			{"log_limit_low_mib", cfg.log_deleter.limit_low_mib},
			
			{"simulated_io_slowdown_ms", cfg.simulated_io_slowdown_ms},
			{"hourly_interval_s", cfg.hourly_interval_s},
			
			// Time between losing all network pings and auto-rebooting, in seconds
			
			{"auto_reboot_timeout_s", cfg.auto_reboot_timeout_s},
			{"watchdog_kernel_uptime_threshold_s", cfg.watchdog_kernel_uptime_threshold_s},
			{"hw_watchdog_pet_interval", cfg.hw_watchdog_pet_interval},

			/* How long to wait before rebooting the nuc if we do not see
			a notification light connected */
			{"max_t_light_connection_min", cfg.max_t_light_connection_min},
			{"min_t_bw_reboots_hrs", cfg.min_t_bw_reboots_hrs},
			{"max_reboots_per_day_for_light_fix", cfg.max_reboots_per_day_for_light_fix},
			{"max_hrs_to_set_reboots_per_day", cfg.max_hrs_to_set_reboots_per_day}
		},
		{
			// Just in case the cloud isn't sending us on/off commands,
			// use this to lock the watchdog so Alert is always on.
			{"always_on", cfg.always_on},
			
			// If this is true, and the system agent doesn't appear to be
			// running, try to bootstrap it
			{"backfill_agent", cfg.backfill_agent},
			
			// Writes HTTP POST request and response for heartbeat
			// to stderr (the console)
			{"show_http_traffic", cfg.show_http_traffic},
			
			// Writes the dynamicSettings.xml file to stderr when
			// launching Alert
			{"show_dynamic_settings", cfg.show_dynamic_settings},
			
			{"disable_fullscreen_chromium", cfg.chromium_subprocess.disable_fullscreen_chromium},
			
			// Auto-rebooting is needed for Persees to fix their Wi-Fi.
			// For NUCs, it works around a yet-undiagnosed network issue.
			// See https://wiki.vst.best/en/tech/from-gitea/from_openproject/wiki/wiki/explanation/vstalert_auto_rebooting
			
			{"enable_internet_less_va", cfg.enable_internet_less_va},

			{"enable_auto_reboot", cfg.enable_auto_reboot},
			{"enable_hw_watchdog", cfg.enable_hw_watchdog},
			// All the updater code is gated behind this. If you
			// turn it off, AlertWatch won't even check what version
			// is installed, and it will ignore any expected version
			// from the server.
			{"enable_auto_updates", cfg.enable_auto_updates},
			{"enable_auto_wifi", cfg.enable_auto_wifi},
			{"enable_auto_wifi_rescan", cfg.wifi.enable_auto_wifi_rescan},
			{"enable_auto_flirc_config", cfg.enable_auto_flirc_config},

			{"enable_sd_read_only_fix", cfg.enable_sd_read_only_fix},

			{"enable_fix_alsa", cfg.chromium_subprocess.enable_fix_alsa},
			
			// AlertWatch deletes its own logs based on a byte quota if enabled
			{"enable_log_deleting", cfg.log_deleter.enable_delete},
			
			// AlertWatch allows server-initiated key rotation 
			// for the notification server if enabled
			{"enable_key_rotation_2", cfg.key_rotation_2.enable},
			
			// Delete old version folders / version tarballs
			{"enable_delete_old_versions", cfg.enable_delete_old_versions},

			{"enable_display", cfg.enable_display},
			
			// Fix flip-symlink.bash and flip-symlink-2.bash in 
			// ~/VirtuSense/VirtuAlert
			{"enable_fix_flip_scripts", cfg.enable_fix_flip_scripts},
			
			{"enable_ptth", cfg.enable_ptth},
			{"enable_udp_test", cfg.enable_udp_test},
			{"enable_qr_scanner", cfg.enable_qr_scanner},
			{"enable_require_config_signature", cfg.enable_require_config_signature},
			{"enable_reboot_suppression", cfg.enable_reboot_suppression},
			
			{"enable_heartbeat_method_get", cfg.enable_heartbeat_method_get},
			{"enable_effective_config", cfg.enable_effective_config},
			{"enable_unique_hostname", cfg.enable_unique_hostname},
            
			// Shows more detail about the BlueTooth numpad
			{"show_numpad_debug", cfg.show_numpad_debug},
			{"show_polling_debug", cfg.show_polling_debug},
			
			{"show_updater_debug", cfg.show_updater_debug},
			{"show_chromium_debug", cfg.chromium_subprocess.show_chromium_debug},
			{"show_config_debug", cfg.show_config_debug},
			{"show_alert_debug", cfg.show_alert_debug},
			{"show_wifi_debug", cfg.wifi.show_wifi_debug},
			{"show_flirc_debug", cfg.show_flirc_debug},
			{"show_key_debug", cfg.show_key_debug},
			// Prints VirtuAlert's heartbeat
			{"show_liveness_debug", cfg.show_liveness_debug},
			{"show_log_debug", cfg.log_deleter.enable_debug},
			{"show_key_rotation_2_debug", cfg.key_rotation_2.show_debug},
			{"show_decision_debug", cfg.show_decision_debug},
			{"show_reboot_debug", cfg.show_reboot_debug},
			
			// If a system is being recalled, set this. It will give up on
			// running VirtuAlert and show up as orange on the server.
			{"stand_down", cfg.stand_down},
			
			{"enable_health_check", cfg.enable_health_check},
			
			// If enabled, AlertWatch is just running as a system agent on
			// a kiosk, not on a VSTAlert / VSTOne sensor.
			{"be_kiosk", cfg.be_kiosk},
			{"ptth_quic_use_tcp", cfg.ptth_quic_use_tcp},
			{"use_chromium_in_kiosk_mode", cfg.use_chromium_in_kiosk_mode},
			{"run_native_kiosk_app", cfg.run_native_kiosk_app},

			{"enable_reboot_fix_notification_light", cfg.enable_reboot_fix_notification_light}
		},
	};
}

ConfigParseResult::ConfigParseResult (): valid (false), complete (false) {}

string WatchdogConfig::load_from_file (const string & filename) {
	if (filename.empty ()) {
		return "";
	}
	
	const auto jsonString = string_from_file (filename);
	if (jsonString.size () == 0) {
		return "";
	}

	return jsonString;
}

ConfigParseResult WatchdogConfig::load_from_json (const string & jsonString)
{
	ConfigParseResult rc;

	if (jsonString == "") {
		return rc;
	}

	// True if every field we've checked has been valid
	// This allows us to mark a field as bad but keep reading,
	// or early return and still have valid == false.
	bool valid_so_far = true;
	bool complete_so_far = true;
	
	json j;
	try {
		j = json::parse (jsonString);
	}
	catch (const json::exception &) {
		rc.errors.push_back ("JSON is invalid");
		return rc;
	}
	if (! j.is_object ()) {
		return rc;
	}
	
	// This is const because the const only applies to the references, not
	// what the references apply to. So we're still allowed to modify the values.
	// This is not a violation of C++'s const rules, but in Rust it probably would
	// be considered 'mut'.
	
	const auto key_value_pairs = get_key_value_pairs (*this);
	
	for (const auto & pair: key_value_pairs.strings) {
		if (! readString (j, pair.key, pair.output)) {
			complete_so_far = false;
			rc.errors.push_back (pair.key);
		}
	}
	
	for (const auto & pair: key_value_pairs.i32s) {
		if (! readI32 (j, pair.key, pair.output)) {
			complete_so_far = false;
			rc.errors.push_back (pair.key);
		}
	}
	
	for (const auto & pair: key_value_pairs.bools) {
		if (! readBool (j, pair.key, pair.output)) {
			complete_so_far = false;
			rc.errors.push_back (pair.key);
		}
	}
	
	if (get_sensor_reset_caution () == SensorResetCaution::Unknown) {
		valid_so_far = false;
	}
	
	// Only set valid to true when we're sure we have good values for
	// every field
	rc.valid = valid_so_far;
	rc.complete = complete_so_far;
	return rc;
}

ConfigParseResult WatchdogConfig::load_from_file (const QString & filename)
{
	const string jsonString = load_from_file (filename.toUtf8 ().toStdString ());
	return load_from_json(jsonString);
}

// This can't be const because of a flaw in the ReadPairs structs

json WatchdogConfig::to_json () {
	const auto key_value_pairs = get_key_value_pairs (*this);
	
	json j = {};
	
	for (const auto & pair: key_value_pairs.strings) {
		j [pair.key] = pair.output.toUtf8 ().toStdString ();
	}
	
	for (const auto & pair: key_value_pairs.i32s) {
		j [pair.key] = pair.output;
	}
	
	for (const auto & pair: key_value_pairs.bools) {
		j [pair.key] = pair.output;
	}
	
	// Remove some junk that nobody cares about and that takes up space in
	// the server's disk and time on the network
	
	// Also censor secrets if needed
	
	const string deny_list [] {
		"chromium_data_dir",
		"config_https_endpoint_2",
		"config_interval",
		"config_timeout",
		"delta_log_path",
		"display_off_hook",
		"display_on_hook",
		"dynamic_settings_config_filename",
		"dynamic_settings_expiring_filename",
		"dynamic_settings_expiring_time",
		"dynamic_settings_filename",
		"dynamic_settings_source",
		"enable_delete_old_versions",
		"enable_fix_alsa",
		"enable_fix_flip_scripts",
		"enable_log_deleting",
		"enable_ptth",
		"enable_udp_test",
		"heartbeat_filename",
		"heartbeat_reply_timeout",
		"heartbeat_wifi_trigger_interval",
		"hourly_interval_s",
		"key_expiring_seconds",
		"key_rotate_grace_seconds",
		"keyring_filename",
		"log_index_path",
		"log_limit_high_mib",
		"log_limit_low_mib",
		"minimum_date",
		"numpad_connected_hook",
		"ptth_exe",
		"sdcard_config_path",
		"sdcard_data_path",
		"sensor_reset_caution",
		"show_alert_debug",
		"show_chromium_debug",
		"show_config_debug",
		"show_decision_debug",
		"show_dynamic_settings",
		"show_flirc_debug",
		// "show_http_traffic",
		"show_key_debug",
		"show_key_rotation_2_debug",
		"show_liveness_debug",
		"show_log_debug",
		"show_numpad_debug",
		"show_polling_debug",
		"show_reboot_debug",
		"show_updater_debug",
		"show_wifi_debug",
		"simulated_io_slowdown_ms",
		"ssh_authorized_keys_file",
		"update_poll_interval",
		"updater_creds",
		"updater_relaunch_period",
		"updater_timeout",
		// "updater_repo",
		"vst_alert_display",
		"vst_alert_exe",
		"vst_alert_heartbeat_timeout",
		"vst_alert_ld_library_path",
		"vst_alert_relaunch_period",
		"vst_alert_start_timeout",
		"vst_alert_stop_timeout",
		"wifi_exe",
		"wifi_timeout",
	};
	
	for (const auto & s: deny_list) {
		j.erase (s);
	}
	
	return j;
}

SensorResetCaution WatchdogConfig::get_sensor_reset_caution () const 
{
	const auto & s = sensor_reset_caution;
	
	// Possible future values:
	// 50 - Only reset before a video call, if VirtuAlert crashes, or when AlertWatch first starts
	
	if (s == "0") {
		// Never reset the sensor. This is the default for Orbbec, where
		// the color and depth cameras are separate and video calling
		// usually works fine.
		
		return SensorResetCaution::Never;
	}
	else if (s == "50") {
		// Don't reset the sensor when starting a video call.
		// Otherwise, act the same as 100 Always.
		
		return SensorResetCaution::C50;
	}
	else if (s == "100") {
		// Always reset the sensor before starting VirtuAlert or Chromium.
		// This is the default for NUC (Kinect) where the cameras can
		// easily go into a bad state and need a reset.
		
		return SensorResetCaution::Always;
	}
	
	// If we can't match it with any known value, the config layer is invalid
	// and should not be loaded. In that case we will fall back on other
	// layers.
	
	return SensorResetCaution::Unknown;
}

optional <WatchdogConfig> load_initial_config (Logger * l) {
	WatchdogConfig config;

	const string versioned_dir ("installed-version/AlertWatch/configs");
	// TODO: Switch these based on site
	const auto config_per_platform_fn = versioned_dir + "/platforms/" + Platform::name () + ".json";

	// The QR layer(s) are allowed to be invalid - We'll just skip them if they're
	// missing or something
	
	for (const auto & fn: vector {
		QString ("watchdog-config-qr-serial.json"),
	})
	{
		const auto result = config.load_from_file (fn);
	}

	for (const auto &fn : vector{
			 QString::fromStdString (config_per_platform_fn),
			 QString ("installed-version/watchdog-config-product.json"),
		 }) {
		const auto result = config.load_from_file (fn);
		if (! result.valid) {
			cerr << "Config file is invalid:" << fn.toStdString() << endl;
			if (l != nullptr) {
				l->write_line ("Config invalid, exiting.");
			}
			
			return nullopt;
		}
	}

	// Load serial_number from /data/VirtuSense/VirtuAlert/watchdog-config-local.json
	string serial_number;
	const string local_config_path = "/data/VirtuSense/VirtuAlert/watchdog-config-local.json";

	try {
		std::ifstream file (local_config_path);
		if (!file) {
			throw std::runtime_error ("Failed to open file: " + local_config_path);
		}

		nlohmann::json json_data;
		file >> json_data; // Parse JSON

		// Ensure the key exists
		if (json_data.contains ("serial_number") && json_data["serial_number"].is_string ()) {
			serial_number = json_data["serial_number"].get<std::string> ();
		} else {
			throw std::runtime_error ("Missing or invalid 'serial_number' in JSON.");
		}
	} catch (const std::exception &e) {
		cerr << "Error reading serial number: " << e.what () << endl;
		if (l != nullptr) {
			l->write_line ("Error reading serial number, skipping site-specific config.");
		}
		return config; // Return config without site-specific settings
	}

	// Extract the first 5 characters from serial_number
	string serial_prefix = serial_number.substr (0, 5);

	// Locate the correct site-specific config file
	string config_per_site_fn;
	for (const auto &entry : fs::directory_iterator (versioned_dir + "/sites")) {
		if (entry.is_regular_file ()) {
			string filename = entry.path ().filename ().string ();
			if (filename.size () >= 5 && filename.substr (0, 5) == serial_prefix) {
				config_per_site_fn = entry.path ().string ();
				break; // Found the correct site config, exit loop
			}
		}
	}

	// If no matching site config is found, log and return
	if (config_per_site_fn.empty ()) {
		cerr << "No matching site config found for serial: " << serial_number << endl;
		if (l != nullptr) {
			l->write_line ("No valid site config found, skipping site-specific config.");
		}
		return config;
	}

	// Load site-specific config if found
	const auto result = config.load_from_file (QString::fromStdString (config_per_site_fn));
	if (!result.valid) {
		cerr << "Site config file is invalid: " << config_per_site_fn << endl;
		if (l != nullptr) {
			l->write_line ("Site config invalid, exiting.");
		}
		return nullopt;
	}

	return config;
}

optional <WatchdogConfig> load_config (Logger * l, WatchdogConfig config) {
	const string config_local_fn ("watchdog-config-local.json");
	
	for (const auto & fn: vector {
		QString::fromStdString (config_local_fn),
	})
	{
		const auto result = config.load_from_file (fn);
		if (! result.valid) {
			cerr << "Config file is invalid:" << fn.toStdString() << endl;
			if (l != nullptr) {
				l->write_line ("Config invalid, exiting.");
			}
			
			return nullopt;
		}
	}
	
	{
		auto candidate = config;
		
		const QString configCloudFn = "watchdog-config-cloud.json";
		const auto result = config.load_from_file (configCloudFn);
		if (! result.valid) {
			qDebug() << "Cloud config file is invalid:" << configCloudFn;
			if (l != nullptr) {
				l->write_line ("Cloud config invalid, ignoring it.");
			}
		}
		else {
			config = candidate;
		}
	}
	
	return config;
}

void reload_local_cloud_configs (WatchdogConfig & candidate_config, const string & local, const string & cloud, const QString & fn_local, const QString & fn_cloud, const Logger & logger) {
	// apply config settings
	// Layer the local config on that, if possible...
	const auto result_local = candidate_config.load_from_json(local);
	if (! result_local.valid) {
		qDebug() << "Local config file is invalid:" << fn_local;
		logger.write_line ("Local config invalid.");
		return;
	}
	// Layer the cloud config on that, if possible...
	auto candidate_config_2 = candidate_config;
	const auto result_cloud = candidate_config_2.load_from_json(cloud);
	if (! result_cloud.valid) {
		qDebug() << "Cloud config file is invalid:" << fn_cloud;
		logger.write_line ("Cloud config invalid.");
	} else {
		candidate_config = candidate_config_2;
	}
}

void reload_alertwatch_config (WatchdogConfig & config, const WatchdogConfig & initial_config, const Logger & logger) {
	// Clone the versioned config...
	auto candidate_config = initial_config;
	
	// load config data from local and cloud config setting files
	const QString fn_local ("watchdog-config-local.json");
	const auto config_local = candidate_config.load_from_file (fn_local.toUtf8 ().toStdString ());
	const QString fn_cloud ("watchdog-config-cloud.json");
	const auto config_cloud = candidate_config.load_from_file (fn_cloud.toUtf8 ().toStdString ());

	reload_local_cloud_configs (candidate_config, config_local, config_cloud, fn_local, fn_cloud, logger);
	
	// And use the result as our final config
	config = candidate_config;
	
	// Set internetless flags here
	if (config.enable_internet_less_va) {
		config.always_on = true;
		config.enable_auto_reboot = false;
		config.enable_auto_wifi = false;
		config.enable_qr_scanner = false;
	}
}

int watchdog_config_test() {
	// watchdog-config layers: each layer overrides config settings below it
	//
	// top |       cloud       |
	// 	   |       local       |
	//     | default/versioned |

	// 1. check some values are at default state -> default/versioned layer
	auto initial_config = load_initial_config(nullptr);
	if (! initial_config) {
		return 1;
	}
	auto config = std::move (*initial_config);

	const auto default_config = config;

	const json default_config_json = {
		{"heartbeat_https_endpoint", "https://demo.vstalert.com/notifications/actions/action"},
		{"dynamic_settings_expiring_time", 1800000},
		{"auto_reboot_timeout_s", 120},
		{"enable_qr_scanner", true},
		{"enable_health_check", true},
		{"always_on", false},
		{"disable_fullscreen_chromium", false}
	};

	{
		const json actual = {
			{"heartbeat_https_endpoint", config.heartbeat_https_endpoint.toStdString()},
			{"dynamic_settings_expiring_time", config.dynamic_settings_expiring_time},
			{"auto_reboot_timeout_s", config.auto_reboot_timeout_s},
			{"enable_qr_scanner", config.enable_qr_scanner},
			{"enable_health_check", config.enable_health_check},
			{"always_on", config.always_on},
			{"disable_fullscreen_chromium", config.chromium_subprocess.disable_fullscreen_chromium}
		};

		if (actual != default_config_json) {
			cerr << "config_test failed: config actual defualt value differ from expected" << endl;
			return 1;
		}
	}

	// 2.1 add on the local setting layer, and make sure the output changes -> local layer
	{
		const json fake_local_config_json = {
			{"heartbeat_https_endpoint", "http://127.0.0.1:4000/files/heartbeat-ZPWVK5IT.json"},
			{"dynamic_settings_expiring_time", 2400000},
			{"auto_reboot_timeout_s", 60},
			{"enable_qr_scanner", false},
			{"enable_health_check", false},
			{"always_on", true}
		};
		// fake local config change
		config.load_from_json(fake_local_config_json.dump());
		const json actual = {
			{"heartbeat_https_endpoint", config.heartbeat_https_endpoint.toStdString()},
			{"dynamic_settings_expiring_time", config.dynamic_settings_expiring_time},
			{"auto_reboot_timeout_s", config.auto_reboot_timeout_s},
			{"enable_qr_scanner", config.enable_qr_scanner},
			{"enable_health_check", config.enable_health_check},
			{"always_on", config.always_on}
		};

		if (actual != fake_local_config_json) {
			cerr << "config_test failed: config local changes doesn't apply" << endl;
			return 1;
		}
	}

	// 2.2 add on the cloud setting layer, and make sure the output changes -> cloud layer
	{
		const json fake_cloud_config_json = {
			{"disable_fullscreen_chromium", true}
		};
		const json fake_local_cloud_config_json = {
			{"heartbeat_https_endpoint", "http://127.0.0.1:4000/files/heartbeat-ZPWVK5IT.json"},
			{"dynamic_settings_expiring_time", 2400000},
			{"auto_reboot_timeout_s", 60},
			{"enable_qr_scanner", false},
			{"enable_health_check", false},
			{"always_on", true},
			{"disable_fullscreen_chromium", true}
		};
		// fake cloud config change
		config.load_from_json(fake_cloud_config_json.dump());
		const json actual = {
			{"heartbeat_https_endpoint", config.heartbeat_https_endpoint.toStdString()},
			{"dynamic_settings_expiring_time", config.dynamic_settings_expiring_time},
			{"auto_reboot_timeout_s", config.auto_reboot_timeout_s},
			{"enable_qr_scanner", config.enable_qr_scanner},
			{"enable_health_check", config.enable_health_check},
			{"always_on", config.always_on},
			{"disable_fullscreen_chromium", config.chromium_subprocess.disable_fullscreen_chromium}
		};

		if (actual != fake_local_cloud_config_json) {
			cerr << "config_test failed: config cloud changes doesn't apply" << endl;
			return 1;
		}
	}

	// 3. remove the previous changed flag from the local and cloud setting, and make sure the output changes back to default
	{
		const json fake_empty_local_config_json = {{"_", "_"}};
		const json fake_empty_cloud_config_json = {{"_", "_"}};
		// fake local config change
		auto candidate_config = default_config; // reset config to default layer, this is the same as what reload_alertwatch_config function does in config-server.cpp
		const Logger fake_logger("fake_file");
		reload_local_cloud_configs (candidate_config, fake_empty_local_config_json.dump(), fake_empty_cloud_config_json.dump(), "fake_local_config_file", "fake_cloud_config_file", fake_logger);
		config = candidate_config;

		const json actual = {
			{"heartbeat_https_endpoint", config.heartbeat_https_endpoint.toStdString()},
			{"dynamic_settings_expiring_time", config.dynamic_settings_expiring_time},
			{"auto_reboot_timeout_s", config.auto_reboot_timeout_s},
			{"enable_qr_scanner", config.enable_qr_scanner},
			{"enable_health_check", config.enable_health_check},
			{"always_on", config.always_on},
			{"disable_fullscreen_chromium", config.chromium_subprocess.disable_fullscreen_chromium}
		};

		if (actual != default_config_json) {
			cerr << "config_test failed: config doesn't set to default after remove a flag" << endl;
			return 1;
		}
	}

	// test passed
	return 0;
}

void apply_singleton_configs(const nlohmann::json & aw_settings, const WatchdogConfig & config, const Logger & logger) {
	if (aw_settings.find("enable_fsck_at_reboot") != aw_settings.end() 
		&& QString::fromStdString(aw_settings["enable_fsck_at_reboot"]) != config.enable_fsck_at_reboot
	) {
		const string val = aw_settings["enable_fsck_at_reboot"];
		ostringstream log_s;
		log_s << "KON3PSDC cloud want fsck at reboot: " << val;
		if (val == "true") {
			const string rc = toggle_fsck_at_reboot(true, logger) ? "succeed" : "failed";
			log_s << ", " << rc;
		} else if (val == "false") {
			const string rc = toggle_fsck_at_reboot(false, logger) ? "succeed" : "failed";
			log_s << ", " << rc;
		} else {
			log_s << ", ignored";
		}
		logger.write_line (log_s.str());
	}

	if (aw_settings.find("swap_memory_size") != aw_settings.end() 
		&& QString::fromStdString(aw_settings["swap_memory_size"]) != config.swap_memory_size
	) {
		const string val = aw_settings["swap_memory_size"];
		ostringstream log_s;
		log_s << "QM22A6OP cloud want to set swap memory: " << val;
		QProcess p;
		const QString script_path = "/home/vst/VirtuSense/VirtuAlert/installed-version/AlertWatch/setup-swap-memory.bash";
		p.start("/usr/bin/bash", QStringList{script_path, QString::fromStdString(val),});
		if (! p.waitForFinished(10000)) {
			p.kill();
			log_s << ", timeout";
		} else {
			log_s << ", rc: " << p.exitCode();
		}
		log_s << ", stdout: " << p.readAllStandardOutput().toStdString();
		log_s << ", stderror: " << p.readAllStandardError().toStdString();
		logger.write_line (log_s.str());
	}

	if (aw_settings.find("enable_hdmi_emulator") != aw_settings.end() 
		&& QString::fromStdString(aw_settings["enable_hdmi_emulator"]) != config.enable_hdmi_emulator
	) {
		const string val = aw_settings["enable_hdmi_emulator"];
		ostringstream log_s;
		log_s << "NWPQPVX2 cloud want hdmi emulator: " << val;
		QProcess p;
		const QString script_path = "/home/vst/VirtuSense/VirtuAlert/installed-version/AlertWatch/setup-hdmi-emulator.bash";
		p.start("/usr/bin/bash", QStringList{script_path, QString::fromStdString(val),});
		if (! p.waitForFinished(10000)) {
			p.kill();
			log_s << ", timeout";
		} else {
			log_s << ", rc: " << p.exitCode();
		}
		log_s << ", stdout: " << p.readAllStandardOutput().toStdString();
		log_s << ", stderror: " << p.readAllStandardError().toStdString();
		logger.write_line (log_s.str());
	}
}

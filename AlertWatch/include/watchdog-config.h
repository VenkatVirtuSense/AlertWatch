#pragma once

#include <optional>
#include <stdint.h>
#include <string>

#include <QString>
#include <QVector>

#include "json.hpp"

#include "api-key-notifications-settings.h"
#include "chromium-subprocess-settings.h"
#include "config-parse-result.h"
#include "log-deleter.h"
#include "wifi-config.h"

struct Logger;

enum class SensorResetCaution {
	Never,        // "0"
	C50,          // "50" - Don't reset when starting a video call
	Always,       // "100"
	Unknown,      // Bad - Fail the config if this happens
};

enum class SensorReadyEvent {
	VideoCallStarting,
	VirtuAlertFinished,
	VirtuAlertStoppedCamera,
};

bool handle_sensor_ready_event (SensorResetCaution c, bool b, SensorReadyEvent e);

class WatchdogConfig {
public:
	ConfigParseResult parseResult;
	
	// These are all loaded verbatim from the JSON file
	
	// Fields are marked "Reloadable" if AlertWatch can change them at runtime
	// by reloading watchdog-config-local.json. 
	// Some fields can be reloaded by can't take effect until VirtuAlert restarts.
	// Those are still marked "Reloadable".
	
	QString dynamic_settings_source = "installed-version/Alert/dynamicSettings.xml";
	QString dynamic_settings_filename = "/run/virtualert/dynamicSettings-notifications.xml";
	QString dynamic_settings_config_filename = "/run/virtualert/dynamicSettings-config.xml";
	QString heartbeat_filename = "/run/virtualert/heartbeat";
	QString heartbeat_https_endpoint = "https://demo.vstalert.com/notifications/actions/action";
	QString heartbeat_healthcheck_endpoint = "https://healthcheck.vstalert.com/sensor/healthcheck";
	
	// Not reloadable
	QString minimum_date = "2022-12-10";
	
	// These vst_alert ones are reloadable, 
	// but won't take effect until VirtuAlert's next launch.
	QString vst_alert_exe = "installed-version/Alert/VirtuAlertOrbbec";
	QString vst_alert_display = ":0";
	QString vst_alert_working_dir;
	
	QString serial_number = "00000000";
	QString numpad_connected_hook = "installed-version/AlertWatch/disable-numpads.lua";
	QString updater_repo = "https://vstalert-update.com/alert-updates";
	QString updater_creds = "user:ivy spill flask dent scoff dill dove panda taunt wilt";
	QString config_https_endpoint = "https://poach-decor-relay.vstalert-update.com/prod/config-endpoint/v2/config";
	QString sdcard_data_path;
	QString sdcard_config_path;
	QString keyring_filename = "installed-version/AlertWatch/keyring.json";
	QString delta_log_path;
	QString firmware_db_path = "/home/vst/VirtuSense/VirtuAlert/alert_watch_persistent/firmware.sqlite";
	QString hb_curl_log_path = "/home/vst/VirtuSense/VirtuAlert/VST_SD/curlLog/Heartbeat";
	
	// Not reloadable
	QString dynamic_settings_expiring_filename = "/run/virtualert/dynamicSettings-editable.xml";
	QString remote_config = "combined.fcfg";
	
	// Reloadable, takes effect when PTTH next starts
	QString ptth_exe = "installed-version/ptth/ptth_multi_call_server";
	
	// Relative to $HOME since I don't want to mess with usernames at this level
	QString ssh_authorized_keys_file = ".ssh/authorized_keys";
	
	// Reloadable
	// Uses a fractional decimal system like in libraries:
	// 0 means, never reset the sensor,
	// 100 means, always reset the sensor.
	// If we have to add more in the middle, we can do 50, 10, etc.
	// If we want more caution, we can do 150 or 200.
	// If we run out of whole numbers, we can do 0.5 to mean more cautious
	// than 0 but less cautious than 1.
	// All the numbers are known, and they're not used for math, so a string
	// is appropriate for this.
	
	QString sensor_reset_caution = "0";
	
	// If not empty, AlertWatch will try to set the computer's local timezone
	// from this. e.g. "America/Chicago" for Central timezone.
	
	QString local_timezone = "";

	// If not empty, AlertWatch will try to set the computer's NTP server.
	// After synchronized with an NTP server, the system time may change to match the time provided by the NTP server.
	QString ntp_servers = "";
	
	// Bytes per second. e.g. "1000" for a Persee with really bad WiFi,
	// so it won't mess up its own heartbeats trying to update.
	
	QString updater_throttle = "10000000";
	
	// Reloadable, applies when PTTH_QUIC is started
	
	QString ptth_quic_cert_url = "https://vstalert-update.com/pub/femur-pulse-volt/quic_server.crt";
	QString ptth_quic_relay_addr = "165.22.184.120:443";
	
	// Soft-reboot the whole system if this string matches our own instance ID
	
	QString system_reboot = "";

	// Soft-reboot the whole system to fix sd-read-only if this string matches our own instance ID

	QString system_reboot_sd_read_only = "";

	QString power_cycle_from_ACS = "";

	QString enable_fsck_at_reboot = "";
	QString enable_hdmi_emulator = "";
	QString swap_memory_size = ""; // GB
	
	/// Which set of customer TLS certs to trust. Reloadable, applied during system control tick.
	/// The certs are versioned in Git and packaged with AlertWatch.
	/// 
	/// Empty string means don't try to control the system certs.
	/// "none" means delete and untrust all our customer certs.
	/// "10113000" means install and trust the certs for customer 10113000.
	
	QString trust_certs = "";
	
	int32_t heartbeat_interval = 2000;
	int32_t vst_alert_start_timeout = 50000;
	int32_t vst_alert_stop_timeout = 5000;
	int32_t vst_alert_heartbeat_timeout = 4000;
	int32_t vst_alert_relaunch_period = 10000;
	int32_t heartbeat_reply_timeout = 10000;
	int32_t updater_timeout = 3600000;
	int32_t updater_relaunch_period = 60000;
	int32_t config_interval = 30000;
	int32_t config_timeout = 30000;
	int32_t update_poll_interval = 30000;
	int32_t healthcheck_poll_interval = 30000;
	int32_t heartbeat_wifi_trigger_interval = 20000;
	int32_t hw_watchdog_pet_interval = 20000;
	int32_t hw_watchdog_check_uptime_interval = 30000;
	int32_t max_reboots_per_day_for_light_fix = 3;
	int32_t max_t_light_connection_min  = 5;
	int32_t min_t_bw_reboots_hrs = 1;
	int32_t max_hrs_to_set_reboots_per_day = 24.0;
	
	// Reloadable
	int32_t dynamic_settings_expiring_time = 1800000;
	
	// Seconds
	int32_t key_expiring_seconds = 2592000;
	int32_t key_rotate_grace_seconds = 10;
	
	// Milliseconds
	int32_t simulated_io_slowdown_ms = 0;
	
	// Seconds
	int32_t hourly_interval_s = 3600;
	int32_t daily_interval_s = 86400;
	
	int32_t auto_reboot_timeout_s = 120;
	int32_t watchdog_kernel_uptime_threshold_s = 300;

	bool always_on = false;
	bool backfill_agent = false;

	bool enable_internet_less_va = false;
	
	bool enable_auto_reboot = true;
	bool enable_auto_updates = true;
	bool enable_auto_wifi = true;
	bool enable_delete_old_versions = false;
	bool enable_display = false;
	bool enable_fix_flip_scripts = false;
	bool enable_hw_watchdog = true;

	// Check if the system is read-only and attempt to fix it whenever there is a write operation failure
	bool enable_sd_read_only_fix = true;
	
	// Not reloadable
	bool enable_auto_flirc_config = false;
	
	// Reloadable, takes effect on notifications tick
	bool enable_ptth = true;
	
	// Reloadable, takes effect on config tick
	bool enable_udp_test = false;
	
	// Reloadable, feature flag for QR scanner
	bool enable_qr_scanner = true;
	
	// Feature flag for config signatures - One day it'll be turned back on
	bool enable_require_config_signature = false;
	
	// Feature flag, reloadable
	bool enable_reboot_suppression = false;
	
	// Only for debugging. Set this to true and the heartbeat will be sent as GET
	// instead of POST. This allows you to use PTTH or Python's HTTP server or
	// some other local web server for debugging, since they can't serve POSTs.
	// Reloadable.
	bool enable_heartbeat_method_get = false;
	
	// Feature flag, not reloadable
	bool enable_effective_config = false;
	
	// Feature flag, reloadable
	bool enable_unique_hostname = false;
	bool enable_reboot_fix_notification_light = false;
	
	// Reloadable
	bool show_http_traffic = false;
	bool show_dynamic_settings = false;
	bool show_numpad_debug = false;
	
	// Might leak memory if it's reloaded - Be careful
	bool show_alert_debug = false;
	
	// Reloadable
	bool show_liveness_debug = false;
	bool show_polling_debug = false;
	bool show_updater_debug = false;
	bool show_config_debug = false;
	bool show_flirc_debug = false;
	bool show_key_debug = false;
	bool show_decision_debug = false;
	bool show_reboot_debug = false;
	bool stand_down = false;
    bool use_chromium_in_kiosk_mode = false;
    bool run_native_kiosk_app = false;
	
	// Reloadable
	bool enable_health_check = true;
	
	// Not reloadable
	bool be_kiosk = false;
	
	// Reloadable, applies when PTTH_QUIC is started
	bool ptth_quic_use_tcp = false;
	
	ChromiumSubprocess::Settings chromium_subprocess;
	LogDeleter::Config log_deleter;
	ApiKeyNotificationsSettings key_rotation_2;
	Wifi::Config wifi;
	
	// These ones aren't configurable, but I want them centralized
	QString cacert_path = "installed-version/AlertWatch/cacert.pem";

	WatchdogConfig () {
		// Default constructor
		// All the config setting field are initialized above.
	};
	
	ConfigParseResult load_from_file (const QString & filename);
	std::string load_from_file (const std::string & filename);
	ConfigParseResult load_from_json (const std::string & jsonString);
	
	// Unfortunately this can't be const because of how I implemented the ReadPairs
	// thing. I could fix it, but I'd have to replace all the config fields 
	// with something else, and it would get complicated.
	
	nlohmann::json to_json ();
	
	SensorResetCaution get_sensor_reset_caution () const;
};

// Raw pointer because C++ doesn't have optional references
std::optional <WatchdogConfig> load_initial_config (Logger *);
std::optional <WatchdogConfig> load_config (Logger *, WatchdogConfig);

void apply_singleton_configs (const nlohmann::json & aw_settings, const WatchdogConfig & config, const Logger & logger);
void reload_alertwatch_config (WatchdogConfig &, const WatchdogConfig &, const Logger &);
void reload_local_cloud_configs (WatchdogConfig &, const std::string &, const std::string &, const QString &, const QString &, const Logger &);

int watchdog_config_test ();

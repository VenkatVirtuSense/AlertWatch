#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <atomic>
#include <optional>
#include <thread>

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QProcess>
#include <QTimer>

#include <curl/curl.h>
#include "Tracy.hpp"

#include "api-key.h"
#include "api-key-notifications.h"
#include "audio_player.h"
#include "auto_reboot.h"
#include "chromium-subprocess.h"
#include "config-server.h"
#include "dynamic-settings.h"
#include "error-codes.h"
#include "expiring-file.h"
#include "hang-checker.h"
#include "heartbeat-virtualert.h"
#include "io-thread.h"
#include "last-run-file.h"
#include "logger.h"
#include "network.h"
#include "persistent-metrics.h"
#include "state-machine.h"
#include "system_control/install_certs.h"
#include "time_zone.h"
#include "timeout-curl.h"
#include "updater_state_machine.h"
#include "utils.h"
#include "watchdog-config.h"
#include "wifi-manager.h"
#include "health-check.h"
#include "hw_watchdog.h"
#include "video-call-diagnostic.h"
#include "usb_monitor.h"
#include "database.h"
#include "http_request.h"

struct HeartbeatReply;
struct LaunchOptions;
struct SepParseOutput;

enum class EAlertLaunchReason {
	InvalidReason,
	AlertCrashed,
	PatientAdmitted,
	PowerCycle,
	AlertUpdated,
	AlertWatchRestarted,
	ConfigChanged,
};

// Trying something

struct WatchdogState {
	WatchdogState ();
	
	const QByteArray & get_machine_id () const;
	
private:
	const QByteArray machine_id;
};

class Watchdog : public QObject {
	Q_OBJECT
public:
	explicit Watchdog (
		const LaunchOptions & lo, 
		const WatchdogConfig & c, 
		const WatchdogConfig & ic,
		const Logger & l
	);
	~Watchdog ();
	
	/// Starts at 0 and counts milliseconds up
	
	int64_t alertwatch_monotonic_time () const;
	
	// No longer const because it updates the metrics
	
	void get_status (AlertStatus & status, const QDateTime & utc_now);
	
	static QString get_actual_alert_version_name ();

signals:
	
protected slots:
	void got_heartbeat_reply (const string& resp, CURLcode curl_code, long http_code, const string& ip, const double& download_bitrate, const double& upload_bitrate);
	void got_healthcheck_heartbeat_reply (const string& resp, CURLcode curl_code, long http_code, const string& ip, const double& download_bitrate, const double& upload_bitrate);
	void got_healthcheck_heartbeat_reply_reboot (CURLcode curl_code, long http_code);
	void got_update_server_reply (const string& resp, CURLcode curl_code, int64_t http_code);
	void got_config_reply (const string& resp, CURLcode curl_code, int64_t http_code);
	void got_mock_usb_config_reply (const QString & mock_acs_reply_str);
	void alert_process_finished (int, QProcess::ExitStatus);
	void timer_timeout ();
	void disable_numpads_process_finished (int, QProcess::ExitStatus);
	void reset_sensor_process_finished (int, QProcess::ExitStatus);
	void sync_vst_sd_process_finished (int, QProcess::ExitStatus);
	void sync_vst_sd_process_output_ready ();
	
protected:
	bool exiting = false;
	bool armed_relauncher = false;
	
	ERebootReason reboot_reason = ERebootReason::Unknown;
	PersistentMetrics::StopReason stop_reason = PersistentMetrics::StopReason::Unknown;
	
	const LaunchOptions & launch_options;
	const WatchdogConfig & initial_config;
	WatchdogConfig config;
	WatchdogState state;
	
	const Logger & logger;
	IoThread io_thread;
	
	DeltaLogger delta_logger;
	DayLogger audio_logger;
	DayLogger camera_logger;
	DayLogger hang_logger;
	DayLogger healthcheck_logger;
	DayLogger hw_watchdog_logger;
	DayLogger lsusb_logger;
	DayLogger microphone_logger;
	DayLogger speaker_logger;
	DayLogger netstat_logger;
	DayLogger video_call_logger;
	DayLogger wifi_logger;
	DayLogger notif_light_logger;
	DayLogger heartbeat_curl_logger;
	DayLogger smartctl_logger;
	
	VirtuSense::TimeZone::Setter timezone_setter;
	VirtuSense::SystemControl::InstallCerts::Installer cert_installer;
	
	// PrometheusLogger prometheus_logger;
	
	// The first time an instance sees an SD card I/O error, log it
	bool any_io_failures_yet = false;
	
	// Write some info to the log every day when reporting to the config server.
	int64_t next_day_ms = 86400 * 1000;
	
	Network::AllInterfacesInfo network_ifaces;
	Wifi::Manager wifi_manager;
	HW_Watchdog::WatchdogManager hw_watchdog_manager;
	VideoCallDiagnositc::Debug video_call_debugger;
	
	const QString instance_id;
	
	// 1. last_run has info about the previous AW instance read from "alert-watch-last-run-fhZdyODpH3s.json"
	//    It is kept around for the entire process lifetime because the data in the JSON file is updated to the info of AW instance by current_run,
	//    and we need the last_run info in multiple places to make decisions.
	const LastRun last_run;
	// 2. current_run is defined in watchdog.cpp with limited scope. It has the info about the current AW instance, and will write it to the JSON file.
	
	Decision::Input2 decision_input;
	std::string server_video_url;
	bool last_sensor_reset_failed = false;
	std::string last_decision_debug_line;
	
	QTimer timer;
	QProcess alert_process;
	QProcess qr_process;
	QProcess reset_light_process;

	QVector <QByteArray> virtu_alert_output_buffers;
	
	int64_t alertwatch_launch_time;
	int64_t alertwatch_heartbeat_send_time;
	std::optional <int64_t> alert_resume_time;
	
	VaHeartbeatState va_heartbeat_state;
	//int64_t last_update_poll_time;
	int64_t last_heartbeat_reply_time;
	int64_t last_config_reply_time;
	QDateTime last_time_light_connected_ts = QDateTime::currentDateTime();

	bool last_heartbeat_succeeded;
	
	bool server_wants_alert_on = false;
	bool server_wants_sshd_on;
	atomic<bool> on_off_changed = false;
	/*
	 * This is set to true when we get an 'off' command followed by an 'on' command.
	 * It's set to false when we get a heartbeat from VirtuAlert.
	 * It's basically a token that allows VirtuAlert to make the calibration sounds
	 * once per admit.
	 */
	bool patient_admitted_delta;
	
	// Similar to patient_admitted_delta, but for silent config changes
	bool config_change_delta;

	// A flag to "signal" the main thread to terminate and kill the QProcess::alert_process from another std::thread
	atomic_bool stop_alert_flag;
	
	DynamicSettings dynamic_settings;
	
	bool need_to_disable_numpads;
	QProcess disable_numpads_process;
	QProcess configure_remote_process;
	QProcess ptth_process;
	
	// qtcurl's CurlEasy is already async so I don't really need CurlMulti
	CurlEasy curl_heartbeat_handle;
	//CurlEasy curl_update_server_handle;
	TimeoutCurl update_curl;
	TimeoutCurl config_curl;
	TimeoutCurl healthcheck_curl;
	std::string last_config_server_ip;
	QString last_applied_ntp_servers;

	USBMonitor usb_monitor;

	AudioPlayer audio_player;
	
	QByteArray heartbeatReplyBuffer;
	//QByteArray updateServerReplyBuffer;
	
	// This gets casted to `void *` by curl so don't change the type
	// without checking that.
	QVector <std::string> heartbeat_reply_headers;
	
	// From the notification server
	std::string last_curl_code;
	std::string last_http_code;
	
	// Updater things
	// Don't read these directly
	// Use expected_version ()
	QString notification_server_expected_version;
	QString update_server_expected_version;
	QString usb_updater_expected_version;
	
	// Do read this
	const QString actual_version;
	
	QProcess updater_process;
	QString updating_version;
	int64_t updater_launch_time;
	int32_t updater_run_count = 0;
	
	bool got_minimum_date;
	bool try_to_connect_wifi = false;
	
	AlertStatus last_status;
	DerivedMetrics metrics;
	PersistentMetrics::Metrics persistent_metrics;
	
	// In alertwatch_monotonic_time space
	int64_t next_hourly_status_ms;
	int64_t next_daily_status_ms;
	
	// I use QDateTime here because it's what Qt returns.
	// If it ever differs, I immediately reload the config file.
	
	QDateTime local_config_mtime;
	QDateTime usb_config_mtime;
	
	ExpiringFile dynamic_settings_expiration;
	
	CloudConfigState cloud_config;
	
	ChromiumSubprocess::Controller chromium;
	
	QProcess chromium_kiosk;
    QProcess native_kiosk_app;
	QProcess unclutter_process;

    QProcess restart_nm_process;
    int64_t last_nm_restart_time;

	
	// Manager for client-initiated key rotation, on the config server
	ApiKeyManager api_key_manager;
	
	// Fields for server-initiated key rotation, on the notifications server
	ApiKeyNotifications api_key_manager_notifications;
	
	// Maybe I should come back and organize these fields someday
	
	bool disable_remote;
	
	// For detecting AlertWatch's own hangs
	// Updated in config-server.cpp, get_status
	
	int64_t last_monotonic;
	
	QProcess reset_sensor_process;
	uint32_t sensor_reset_consecutive_failures = 0;
	
	QProcess dropbear_process;
	// The PTTH_QUIC end server, P4
	QProcess ptth_quic_process;
	
	QProcess install_agent_process;
	bool agent_is_installed = false;

	QProcess sync_vst_sd_process; // Process to compress and copy VST_SD directory to USB-updater
	
	std::optional <int64_t> sshd_enable_until;
	std::vector <std::string> sshd_authorized_keys;
	
	uint32_t curl_code_suppressed_reboots = 0;
	bool have_link_local_address = true;
	uint32_t link_local_suppressed_reboots = 0;
	
	HangChecker hang_checker;
	
	ErrorCodes error_codes;
	
	bool tried_to_set_hostname = false;

	const std::string serialPortName = "/dev/vst-display";

	// Health-check related variables and functions
	HealthCheck::HealthCheckManager healthcheck_manager;
	json perform_healthcheck();
	
	bool alert_should_be_on () const;
	QString get_expected_version () const;
	Updater::ExpectedVersionStatus on_expected_version () const;
	
	void updater_debug (const char *) const;
	void updater_debug (Updater::ExpectedVersionStatus) const;
	
	QByteArray get_last_heartbeat () const;
	void flip_and_relaunch (const QString & version);
	void read_alert_heartbeat (int64_t current_time);
	
	void refresh ();
	void refresh_as_kiosk ();
	void refresh_as_sensor ();
	
	void refresh_hostname ();
	void refresh_remote_reboot (int64_t now);
	
	void start_heartbeat_poll ();
	void start_healthcheck_poll ();
	void start_healthcheck_poll_with_reboot ();
	void start_update_poll ();
	void start_config_poll (int64_t now);
	void start_alert (int64_t current_time, EAlertLaunchReason reason);
	void start_sensor_reset ();
	void stop_alert ();
	void handle_heartbeat_reply (const std::string &);
	bool update_should_be_cancelled () const;
	bool update_from_usb () const;
	void reboot (ERebootReason reason, PersistentMetrics::StopReason);
	void exit_alertwatch ();
	bool arm_relauncher ();
	bool is_authkey_stored(const std::string& , const std::string& ,std::string&, std::string&  );
	void save_authkey_to_file(const std::string& , const std::string& , const std::string& , bool,  std::string );

	bool update_display ();
	int configure_serial_port ();

	bool open_serial_communication ();

	Updater::EAutoUpdaterAction auto_updater_decision_tree (
		const QString & expected_version, 
		int64_t current_time
	) const;
	void start_updater (const QString & expected_version, int64_t current_time);
	void handle_auto_updates ();
	
	void update_dynamic_settings ();
	bool save_cloud_config (const std::string & sep_bytes, const SepParseOutput & spo);
	bool apply_cloud_config (const std::string & sep_bytes);
	void try_reload_cloud_config ();
	void udp_ping_config_server ();
	
	// The names are bad:
	// make_config_json - Make a JSON for the config server
	// config_json - The serialized JSON of the config files
	// Also it can't be const because retrieving some of the data
	// it needs cannot be const.
	
	QByteArray make_config_json (const std::string & nonce);
	
	void tick_dropbear ();
	void write_ontime ();
	
	// `name` MUST be a string literal, not a `std::string`
	void hang_checkpoint (const char * name);
	
	PersistentMetrics::StartReason decide_start_reason () const;
	
	bool check_astra_bad () const;
	void update_astra_bad ();
	void send_hw_watchdog_command(HW_Watchdog::CommandType);

	void usb_updater_watchdog();
	bool set_ntp_servers(std::string ntp_servers);
	
	std::string compute_error_code () const;

	QByteArray make_heartbeat_json (const QByteArray & heartbeat_xml, const std::string & actual_version);
	QByteArray make_healthcheck_heartbeat_json ();

	/// Attempt to control the Linux system based on config.
	/// e.g. timezone, TLS certs, etc.
	/// This is called from the config response slot, but I'm not sure exactly where it should go.

	void tick_system_control ();

private:
	Utils::DetectedCameras detected_cameras;
	void reset_notification_light (bool alert_should_be_on, bool alert_is_on);
	void set_reboot_reason_and_stop (ERebootReason input_reboot_reason, PersistentMetrics::StopReason input_stop_reason);
	void power_cycle();
	void initialize_auth_key();
	bool canAttemptPowerCycle(int64_t now, const std::string &filePath);
	void updateRebootTypeLog(bool powerCycleStatus,
							std::optional<int64_t> powerCycleTime,
							const std::string &formattedTime,
							const std::string &filePath);
	bool lastPowerCycleSuccessful = false;

};

#endif // WATCHDOG_H

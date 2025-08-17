#include "database.h"
#include "heartbeat-virtualert.h"
#include "hw_watchdog.h"
#include "platform.h"
#include "io-thread.h"
#include "logger.h"

#include "string.h"
#include "json.hpp"
#include <array>
#include <vector>
#include <regex>

namespace HealthCheck {

using namespace std;
using json = nlohmann::json;

/*
 * CPULoad variables description: 
 * uptime: the uptime of the system (seconds)
 * process_time: the amount of time spent in idle process (seconds)
 * 
 * Links to documentation:
 * https://wiki.vst.best/en/tech/virtualert/how-to/manual-health-check
 * https://manpages.ubuntu.com/manpages/trusty/en/man5/proc.5.html
 */ 
struct Camera {   
	vector<string> status;
	vector<string> usb_port;
	json to_json() const;
};

struct CPULoad {   
	optional<long double> uptime;
	optional<long double> process_time;
	json to_json() const;
};

struct CPUUsage {
	unsigned long long last_total_user = 0, last_total_user_low = 0, last_total_sys = 0, last_total_idle = 0;
	optional<float> get_cpu_usage();
};

struct DisplayInfo {
	bool is_connected = false;
	int width = 0;
	int height = 0;
};

struct MemoryUsage {
	optional<unsigned long long> mem_total;
	optional<unsigned long long> mem_free; // amount of physical memory currently unused
	optional<unsigned long long> mem_available; // amount of memory that can be given instantly to processes without the system going into swap
	json to_json() const;
};

struct NotificationLight {
	optional<string> status;
	optional<string> state;
	optional<string> usb_port;
	json to_json() const;
};

struct Speaker {
	optional<string> name;
	optional<string> volume;
	optional<string> usb_port;
	json to_json() const;
};

struct SysTemperature {
	optional<int64_t> nuc_thermal_zone2_temp;
	optional<int64_t> nuc_thermal_zone3_temp;
	optional<int64_t> nuc_thermal_zone4_temp;
	optional<int64_t> persee_hwmon_device0_temp;
	json to_json(Platform::Platform platform) const;
};

struct SystemVolumes {
	optional<bool> root_blue;
	optional<bool> data;
	json to_json() const;
};

struct TVStatus {
	optional<int> serial_port_command_rc;
	optional<int> tv_power_status_response;
};

struct Bitrates{
	struct BitrateValues{
		double min = -1;
		double ave = -1;
		double max = -1;
	};


	const BitrateValues download_rates;
	const BitrateValues upload_rates;

	json to_json() const;
};

// **************************************** Not in Used ****************************************
struct NetworkError
{
	string interface = "";
	long error_receive = 0;
	long error_transmit = 0;
};

struct NetworkErrorVector
{
	vector<NetworkError> network_error;
	json to_json() const;
};
// ***********************************************************************************************

class HealthCheckManager {
public:
	HealthCheckManager(
		IoThread & input_io_thread, const DayLogger & healthcheck_logger, const DayLogger & smartctl_logger, const string & firmware_db_path, HW_Watchdog::WatchdogManager & hw_watchdog_manager
	) : io_thread (input_io_thread),
		logger(healthcheck_logger),
		smartctl_logger(smartctl_logger),
		firmware_db(firmware_db_path, "CREATE TABLE IF NOT EXISTS firmware_status (device VARCHAR(255) PRIMARY KEY, prev_firmware VARCHAR(255), curr_firmware VARCHAR(255), last_update_date TIMESTAMP)"),
		hw_watchdog_manager(hw_watchdog_manager)
	{};
	~HealthCheckManager() {};

	void set_va_heartbeats(VaHeartbeatDelta input_va_heartbeats) {
		va_heartbeats = input_va_heartbeats;
	};
	void set_video_call_status(bool server_video_command) {
		video_call_is_on = server_video_command;
	};
	void set_reboot_reason(string input_reboot_reason) {
		reboot_reason = input_reboot_reason;
	};
	void set_bitrates(double download_bitrate, double upload_bitrate) {
		download_bitrate_cache.push_back(download_bitrate);
		upload_bitrate_cache.push_back(upload_bitrate);
	};
	void set_now(int64_t input_now) {
		now = input_now;
	};
	json get_prev_healthcheck_result() {
		return prev_healthcheck_result;
	};
	void log_healthcheck(const json data);
	json run_healthcheck();
	json poll_firmware_status();
protected:
	IoThread & io_thread;
	const DayLogger & logger;
	const DayLogger & smartctl_logger;
	HW_Watchdog::WatchdogManager & hw_watchdog_manager;
private:
	const int32_t hourly_interval_ms = 1000 * 3600;
	const int32_t interval_30s_ms = 1000 * 30;
	const int32_t process_wait_time_s = 5000;
	bool tried_risky_health_checks = false;
	bool video_call_is_on = false;
	bool prev_video_call_is_on = false;
	int64_t now = 0;
	int64_t next_log_ms = 0;
	int64_t next_firmware_check_ms = 1000 * 60; // start firmware check after 1min when AW start, wait for the first VA heartbeat
	int64_t next_tv_serial_port_check_ms = 0;
	int64_t next_reboot_count_check_ms = 0;
	int64_t next_smartctl_check_ms = 0;
	optional<QString> lsusb_output;
	optional<QString> lsusb_t_output;
	optional<qint64> prev_va_crash_count;
	vector<double> download_bitrate_cache;
	vector<double> upload_bitrate_cache;
	DataBase2 firmware_db;
	json prev_healthcheck_result;

	map<QString, QString> vidpid_map = { // "vid:pid"
		{"notification_light", "2c0d:0010"},
		{"azure_kinect", "045e:097a"},
		{"orbbec_astra", "2bc5:0403"},
		{"orbbec_astra_pro_plus", "2bc5:060f"},
		{"virc", "2e8a:000a"},
		{"hw_watchdog", "2e8a:acde"},
		{"ptz_usb", "12d3:4322"},
		{"ptz_serial", "067b:23a3"}
	};
	map<QString, QString> known_speakers = { // {pid, vid}
		{"4155", "4c4a"}, // jieli_speaker
		{"2070", "1908"}, // gembird_speaker_2.0
		{"332a", "1908"}, // gembird_speaker
	};
	json nuc8_port_map = {
		{"bus_1", {
			{"port_2", "port_front_right_3.0"},
			{"port_1", "port_front_left_2.0"},
			{"port_4", "port_back_top_3.0"},
			{"port_3", "port_back_bottom_3.0"}
		}},
		{"bus_2", {
			{"port_2", "port_front_right_3.0"},
			{"port_1", "port_front_left_2.0"},
			{"port_4", "port_back_top_3.0"},
			{"port_3", "port_back_bottom_3.0"}
		}},
		{"bus_4", {
			{"port_1", "nuc8_usbc"}
		}}
	};
	json nuc11_port_map = {
		{"bus_3", {
			{"port_2", "port_front_right_3.0"},
			{"port_1", "port_front_left_3.0"},
			{"port_3", "port_back_top_3.0"},
			{"port_7", "port_back_bottom_2.0"}
		}},
		{"bus_4", {
			{"port_2", "port_front_right_3.0"},
			{"port_1", "port_front_left_3.0"},
			{"port_3", "port_back_top_3.0"},
			{"port_7", "port_back_bottom_2.0"}
		}},
		{"bus_2", {
			{"port_3", "nuc11_usbc_1"},
			{"port_2", "nuc11_usbc_2"}
		}}
	};
	json nuc13_port_map = {
		{"bus_3", {
			{"port_2", "port_back_top_3.0"},
			{"port_1", "port_front_right_2.0"},
			{"port_3", "port_back_down_2.0"},
			{"port_7", "port_front_left_2.0"}
		}},
		{"bus_4", {
			{"port_2", "port_back_top_3.0"},
			{"port_1", "port_front_right_2.0"},
			{"port_3", "port_front_left_2.0"} // diff from bus3
		}},
		{"bus_2", {
			{"port_3", "nuc13_usbc_1"},
			{"port_1", "nuc13_usbc_2"}
		}}
	};
	
	optional<string> bios_version;
	optional<string> kernel_version;
	optional<string> mfr_serial_number;
	optional<string> system_image_version;
	optional<QString> cpu_type;
	string reboot_reason;
	json last_firmware_status;
	json system_last_reboot;
	json last_smartctl_data = {
		{"power_cycles", nullptr},
		{"unsafe_shutdowns", nullptr},
	};
	CPUUsage cpu_usage;
	TVStatus last_tv_status;
	VaHeartbeatDelta va_heartbeats;

	// Get health check info from:
	// 1. system file
	MemoryUsage get_memory_usage();
	CPULoad get_system_load();
	SysTemperature get_system_temp(Platform::Platform platform);
	optional<string> get_wifi_signal();
	optional<string> get_kernel_version();
	optional<string> get_system_image_version();
	std::optional<std::tuple<std::string, std::string>> get_bandwidth();
	// 2. system command
	optional<string> get_bios_version();
	optional<string> get_hdmi_signal();
	optional<string> get_mfr_serial_number();
	json get_smartctl_data();
	json get_system_last_reboot();
	string get_reboot_count();
	Camera get_camera_status();
	Speaker get_speaker_status();
	optional<QString> get_cpu_type();
	optional<string> find_device_usb_port(const QString target_vidpid);
	// 3. va heartbeat
	string get_bluetooth_light_status();
	std::string get_bluetooth_light_firmware() const;
	optional<float> get_fps();
	NotificationLight get_notification_light_status();
	optional<string> get_virc_status();
	// 4. va subcommand process
	optional<TVStatus> get_tv_serial_port_status();
	optional<string> tv_power_status_to_string(const optional<TVStatus> curr_response, const TVStatus prev_response);
	optional<string> tv_serial_port_status_to_string(const optional<TVStatus> curr_rc, const TVStatus prev_rc);
	// 5. others
	optional<bool> get_va_crash();
	Bitrates get_bitrates();
	std::string get_display_firmware_version();
	json get_firmware_status(const string & device, const string & installed_firmware);
	// 6. helpers
	DisplayInfo parse_xrandr_output(const string&); // get_HDMI_signal

	// onhold functions
	optional<NetworkErrorVector> get_network_error();
	optional<json> get_usb_ports_status();
	// helpers
	optional<array<unordered_map<int, string>, 2>> parse_lsusb_output(const int, const int, const QString&); // get_usb_port_status
	optional<json> parse_lsusb_t_output(const int, const int, const QString&, const array<unordered_map<int, string>, 2>&);
	json get_ports_info(int&, const int, const QRegExp&, const QStringList&, const unordered_map<int, string>&, json);
	std::string get_wifi_interface();
	bool is_wireless(const string& );
	long long get_bytes(const string&);
};

}

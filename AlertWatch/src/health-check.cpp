/** 
 * Updated 10/23/23, Jack Sun
 *
 * Source links:
 * (1) WiKi:
 *     https://wiki.vst.best/en/technevity/vst-alert-one-healthcheck
 * (2) 
 *     /proc/stat | /proc/uptime: https://manpages.ubuntu.com/manpages/trusty/en/man5/proc.5.html
 *     https://man7.org/linux/man-pages/man5/proc.5.html
 *     /proc/net/ or /sys/class/net/
 *     https://en.cppreference.com/w/cpp/error/system_error
 *     system error
 */

#include "health-check.h"
#include "singleton.h"
#include "utils.h"

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <cmath>
#include <iostream>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QRegularExpression>
#include <dirent.h>
#include <sys/stat.h>
namespace HealthCheck {

using namespace std;

MemoryUsage HealthCheckManager::get_memory_usage() {
	MemoryUsage mem_usage;
	ifstream file("/proc/meminfo");
	if (! file.is_open()) {
		return mem_usage;
	} 
	try {
		string line;
		while (getline(file, line)) {
			istringstream iss(line);
			string key;
			string value;
			iss >> key >> value;
			if (key == "MemTotal:") {
				mem_usage.mem_total = stoull(value);
			} else if (key == "MemFree:") {
				mem_usage.mem_free = stoull(value);
			} else if (key == "MemAvailable:") {
				mem_usage.mem_available = stoull(value);
			}
		}
	} catch (const exception & e) {
		return mem_usage;
	}
	return mem_usage;
}

json MemoryUsage::to_json() const {   
	json mem_usage = json {
		{"total_memory", nullptr},
		{"free_memory", nullptr},
		{"available_memory", nullptr},
	};
	if (mem_total.has_value()) {
		mem_usage["total_memory"] = mem_total.value();
	}
	if (mem_free.has_value()) {
		mem_usage["free_memory"] = mem_free.value();
	} 
	if (mem_available.has_value()) {
		mem_usage["available_memory"] = mem_available.value();
	}
	return mem_usage;
}

CPULoad HealthCheckManager::get_system_load() {
	CPULoad load;
	ifstream file("/proc/uptime");
	if (! file.is_open()) {
		return load;
	}
	try {
		long double uptime;
		long double process_time;
		file >> uptime >> process_time;
		file.close();
		load.uptime = uptime;
		load.process_time = process_time;
	} catch (const exception & e) {
		return load;
	}
	return load;
}

json CPULoad::to_json() const {   
	json cpu_load = json {
		{"uptime", nullptr},
		{"process_time", nullptr},
	};
	if (uptime.has_value()) {
		cpu_load["uptime"] = uptime.value();
	}
	if (process_time.has_value()) {
		cpu_load["process_time"] = process_time.value();
	}
	return cpu_load;
}

optional<float> CPUUsage::get_cpu_usage() {
	unsigned long long total_user = 0, total_user_low = 0, total_sys = 0, total_idle = 0, total = 0;

	ifstream file("/proc/stat");
	if (! file.is_open()) {
		return nullopt;
	}
	string cpu = "";
	file >> cpu >> total_user >> total_user_low >> total_sys >> total_idle;
	file.close();

	float cpu_usage_percent;
	if (total_user < last_total_user || total_user_low < last_total_user_low || total_sys < last_total_sys || total_idle < last_total_idle) {
		//Overflow detection.
		cpu_usage_percent = -1.0;
	}
	else {
		float percent = 0.0;
		total = (total_user - last_total_user) + (total_user_low - last_total_user_low) + (total_sys - last_total_sys);
		percent = total;
		total += (total_idle - last_total_idle);
		percent /= total;
		percent *= 100.0;
		cpu_usage_percent = percent;
	}

	last_total_user = total_user;
	last_total_user_low = total_user_low;
	last_total_sys = total_sys;
	last_total_idle = total_idle;

	return cpu_usage_percent;
}

SysTemperature HealthCheckManager::get_system_temp(Platform::Platform platform) {
	SysTemperature sys_temp;
	int64_t curr_temp = 0;
	ifstream file;
	switch (platform) {
		case Platform::Platform::Nuc:
			file.open("/sys/class/thermal/thermal_zone2/temp");
			if (file.is_open()) {
				file >> curr_temp;
				sys_temp.nuc_thermal_zone2_temp = curr_temp;
				file.close();
			}
			file.open("/sys/class/thermal/thermal_zone3/temp");
			if (file.is_open()) {
				file >> curr_temp;
				sys_temp.nuc_thermal_zone3_temp = curr_temp;
				file.close();
			}
			file.open("/sys/class/thermal/thermal_zone4/temp");
			if (file.is_open()) {
				file >> curr_temp;
				sys_temp.nuc_thermal_zone4_temp = curr_temp;
				file.close();
			}
			break;
		case Platform::Platform::Persee:
			file.open("/sys/class/hwmon/hwmon0/device/temp0_input");
			if (file.is_open()) {
				file >> curr_temp;
				sys_temp.persee_hwmon_device0_temp = curr_temp;
				file.close();
			}
			break;
		default:
			return sys_temp; // unknown platform
			break;
	}
	return sys_temp;
}

json SysTemperature::to_json(Platform::Platform platform) const {  
	json j = {};
	switch (platform) {
		case Platform::Platform::Nuc:
			j["thermal_zone_2"] = nullptr;
			j["thermal_zone_3"] = nullptr;
			j["thermal_zone_4"] = nullptr;
			if (nuc_thermal_zone2_temp.has_value()) {
				j["thermal_zone_2"] = nuc_thermal_zone2_temp.value();
			}
			if (nuc_thermal_zone3_temp.has_value()) {
				j["thermal_zone_3"] = nuc_thermal_zone3_temp.value();
			}
			if (nuc_thermal_zone4_temp.has_value()) {
				j["thermal_zone_4"] = nuc_thermal_zone4_temp.value();
			}
			break;
		case Platform::Platform::Persee:
			j["hwmon0_device"] = nullptr;
			if (persee_hwmon_device0_temp.has_value()) {
				j["hwmon0_device"] = persee_hwmon_device0_temp.value();
			}
			break;
		default:
			j["unknown_platform"] = nullptr;
			break;
	}
	return j;
}

optional<string> HealthCheckManager::get_kernel_version() {
	const auto kernel_version = readFileToStdString ("/proc/version");
	if (kernel_version == "") {
		return nullopt;
	}
	regex version_regex("Linux version ([^\\s]+)");
    smatch match;
    if (regex_search(kernel_version, match,  version_regex)) {
        return match[1].str();
    } 
	return nullopt;
}

optional<string> HealthCheckManager::get_wifi_signal() {
	ifstream file("/proc/net/wireless");
	if (! file.is_open()) {
		return nullopt;
	}
	string line;
	string word;
	int lineCount = 0;
	while (getline(file, line) && (lineCount < 3 )) {
		lineCount++;
		// Check if the wifi information is present. Usually information will be in the third line.
		if( lineCount == 3 ) {
			istringstream iss(line);
			for (int i = 0; i < 4; ++i) {
				if (!(iss >> word)) {
					// If the input has less than four words, return a wifi signal strength of 0
					file.close();
					return nullopt;
				}
			}
		}
	}
	if (word.empty()) {
		return nullopt;
	}
	word.pop_back(); // Removes the last character since there is an extra period after the number
	string wifi_strength = word;
	file.close();
	return wifi_strength;
}


std::optional<std::tuple<std::string, std::string>> HealthCheckManager::get_bandwidth() {
    // Find the active Wi-Fi interface
    std::string interface = get_wifi_interface();

    if (interface.empty()) {
        return std::nullopt;  // No Wi-Fi interface, return empty optional
    }

    int sleep_duration_ms = 1000;

    // Paths to RX and TX byte statistics
    std::string rx_path = "/sys/class/net/" + interface + "/statistics/rx_bytes";
    std::string tx_path = "/sys/class/net/" + interface + "/statistics/tx_bytes";

    // Get initial RX and TX byte counts
    long long initial_rx = get_bytes(rx_path);
    long long initial_tx = get_bytes(tx_path);

    // Sleep for the specified duration (e.g., 1000ms = 1 second)
    std::this_thread::sleep_for(std::chrono::milliseconds(sleep_duration_ms));

    // Get the new RX and TX byte counts after waiting
    long long final_rx = get_bytes(rx_path);
    long long final_tx = get_bytes(tx_path);

    // Calculate the difference in RX and TX bytes
    long long rx_diff = final_rx - initial_rx;
    long long tx_diff = final_tx - initial_tx;

 // Convert bytes to bits (1 byte = 8 bits), and then to **millibits** per second (mbps)
    double rx_mbps = (rx_diff * 8.0 * 1000) / 1000000.0;  // Convert to millibits per second (mbps)
    double tx_mbps = (tx_diff * 8.0 * 1000) / 1000000.0;  // Convert to millibits per second (mbps)

    // If both RX and TX are zero, treat it as no bandwidth
    if (rx_mbps == 0 && tx_mbps == 0) {
        return std::nullopt;  // No bandwidth detected
    }

    // Convert double values to strings with 2 decimal places
    std::ostringstream rx_stream, tx_stream;
    rx_stream << std::fixed << std::setprecision(2) << rx_mbps;
    tx_stream << std::fixed << std::setprecision(2) << tx_mbps;

    return std::make_tuple(rx_stream.str(), tx_stream.str());
}

std::string HealthCheckManager::get_wifi_interface() {
	string wifi_interface;
    DIR* dir;
    struct dirent* ent;

    // Open /sys/class/net/ to list network interfaces
    if ((dir = opendir("/sys/class/net/")) != nullptr) {
        while ((ent = readdir(dir)) != nullptr) {
            string interface_name = ent->d_name;
            // Skip "." and ".."
            if (interface_name != "." && interface_name != "..") {
                // Check if the interface is wireless
                if (is_wireless(interface_name)) {
                    wifi_interface = interface_name;
                    break;  // We found a wireless interface, stop searching
                }
            }
        }
        closedir(dir);
    }
    return wifi_interface;
}

bool HealthCheckManager::is_wireless(const string& interface) {
    struct stat buffer;
    string wireless_path = "/sys/class/net/" + interface + "/wireless";
    return (stat(wireless_path.c_str(), &buffer) == 0);
}

long long HealthCheckManager::get_bytes(const string& path) {
    ifstream file(path);
    long long bytes = 0;
    if (file.is_open()) {
        file >> bytes;
        file.close();
    }
    return bytes;
}

optional<string> HealthCheckManager::get_system_image_version() {
	ifstream file("/layers-used-in-flash.txt");
	if (! file.is_open()) {
		return nullopt;
	}
	string line;
	while (getline(file, line)) {
		if (line.find("version-files") != string::npos) {
			const auto version_path = QString::fromStdString(line).split(" ").last();
			const auto version_json = version_path.split("/").last();
			const auto version = version_json.split(".").first();
			return version.toStdString();
		}
	}
	return nullopt;
}

SystemVolumes get_sd_read_only() {
	SystemVolumes system_volumes;
	system_volumes.root_blue = check_mount_point_read_only("/");
	system_volumes.data = check_mount_point_read_only("/data");
	return system_volumes;
}

json SystemVolumes::to_json() const {
	json system_volumes = json {
		{"root_blue", nullptr},
		{"data", nullptr},
	};
	if (root_blue.has_value()) {
		system_volumes["root_blue"] = root_blue.value();
	}
	if (data.has_value()) {
		system_volumes["data"] = data.value();
	}
	return system_volumes;
}

optional<string> HealthCheckManager::get_bios_version() {
	if (Platform::get() == Platform::Platform::Nuc) {
		QProcess p;
		p.start("sudo", QStringList{"dmidecode", "--string", "bios-version"});
		if (! p.waitForFinished(process_wait_time_s)) {
			p.kill();
			return nullopt;
		}
		return p.readAllStandardOutput().trimmed().toStdString();
	}
	return nullopt;
}

Camera HealthCheckManager::get_camera_status() {
	Camera camera_status;
	const auto detected_cameras = Utils::detect_cameras ();
	if (detected_cameras.timed_out) {
		return camera_status;
	} 

	if (detected_cameras.ptz_usb && detected_cameras.ptz_serial && QFile::exists ("/dev/vst_ptz_camera")) {
		camera_status.status.push_back("detected PTZ");
		const auto port_usb = find_device_usb_port(vidpid_map["ptz_usb"]);
		const auto port_serial = find_device_usb_port(vidpid_map["ptz_serial"]);
		camera_status.usb_port.push_back("(" + (port_usb == nullopt ? "null" : port_usb.value()) + "," + (port_serial == nullopt ? "null" : port_serial.value()) + ")");
	}

	if (detected_cameras.orbbec_astra) {
		camera_status.status.push_back("detected Astra (orbbec_24)");
		const auto port = find_device_usb_port(vidpid_map["orbbec_astra"]);
		camera_status.usb_port.push_back(port == nullopt ? "null" : port.value());
	}
	if (detected_cameras.orbbec_astra_pro_plus) {
		camera_status.status.push_back("detected Astra Pro Plus (orbbec_25)");
		const auto port = find_device_usb_port(vidpid_map["orbbec_astra_pro_plus"]);
		camera_status.usb_port.push_back(port == nullopt ? "null" : port.value());
	}
	if (detected_cameras.azure_kinect) {
		camera_status.status.push_back("detected Kinect");
		const auto port = find_device_usb_port(vidpid_map["azure_kinect"]);
		camera_status.usb_port.push_back(port == nullopt ? "null" : port.value());
	}

	if (!camera_status.status.size()) {
		camera_status.status.push_back("no camera detected");
		camera_status.usb_port.push_back("null");
	}
	return camera_status;
}

json Camera::to_json() const {
	json camera_status = json {
		{"status", nullptr},
		{"usb_port", nullptr},
	};
	if (status.size()) {
		camera_status["status"] = Utils::string_join(status, ";");
	}
	if (usb_port.size()) {
		camera_status["usb_port"] = Utils::string_join(usb_port, ";");
	}
	return camera_status;
}

optional<QString> HealthCheckManager::get_cpu_type() {
	QProcess p;
	const QString cmd = "sudo dmidecode -t system | grep Product";
	p.start("bash", QStringList() << "-c" << cmd);
	if (! p.waitForFinished(process_wait_time_s)) {
		p.kill();
		return nullopt;
	}
	try {
		const QStringList output_list = QString(p.readAllStandardOutput()).split(':');
		return output_list[1].trimmed();
	} catch (const exception & e) {
		return nullopt;
	}
}

optional<string> HealthCheckManager::get_hdmi_signal() {
	QProcess p;
	p.start("xrandr");
	if (! p.waitForFinished(process_wait_time_s)) {
		p.kill();
		return nullopt;
	}

	const auto output = QString::fromUtf8(p.readAllStandardOutput()).toStdString();
	DisplayInfo display_info = parse_xrandr_output(output);
	optional<string> hdmi_status;
	if (display_info.is_connected) {
		hdmi_status = "connected";
	} else {
		hdmi_status = "disconnected";
	}
	return hdmi_status;
}

DisplayInfo HealthCheckManager::parse_xrandr_output(const string& xrandr_output) {
	DisplayInfo info;
	regex dp_regex("DP-[0-9]+ connected.*?([0-9]+)x([0-9]+)");
	regex hdmi_regex("HDMI-[0-9]+ connected.*?([0-9]+)x([0-9]+)");

	smatch matches;
	if (regex_search(xrandr_output, matches, dp_regex) || regex_search(xrandr_output, matches, hdmi_regex)) {
		info.is_connected = true;
		info.width = stoi(matches[1]);
		info.height = stoi(matches[2]);
	}
	return info;
}

optional<string> HealthCheckManager::get_mfr_serial_number() {
	if (Platform::get() == Platform::Platform::Nuc) {
		QProcess p;
		p.start("sudo", QStringList{"dmidecode", "--string", "system-serial-number"});
		if (! p.waitForFinished(process_wait_time_s)) {
			p.kill();
			return nullopt;
		}
		return p.readAllStandardOutput().trimmed().toStdString();
	}
	return nullopt;
}

// This function assumes that there is only one speaker connected to a device.
// If there are multiple speakers connected, it will only report one of them.
Speaker HealthCheckManager::get_speaker_status() {
	Speaker speaker_info;
	QProcess p;
	p.start("pactl", QStringList{"list", "sinks"});
	if (! p.waitForFinished(process_wait_time_s)) {
		p.kill();
		return speaker_info;
	}

	QString line;
	const QString name = "\tName: ";
	const QString volume = "\tVolume: ";
	const QString vid = "\t\tdevice.vendor.id = ";
	const QString pid = "\t\tdevice.product.id = ";
	QString curr_name = "";
	QString curr_volume = "";
	QString curr_vid = "";
	QString curr_pid = "";

	while(p.canReadLine()) {
		if (known_speakers.find(curr_pid) != known_speakers.end() && known_speakers[curr_pid] == curr_vid) {
            speaker_info.name = curr_name.toStdString();
            speaker_info.volume = curr_volume.toStdString();
			speaker_info.usb_port = find_device_usb_port(QString("%1:%2").arg(curr_vid, curr_pid));
            break;
		}
		line = p.readLine();
		if (line.startsWith(name)) {
			curr_name = line.mid(name.size(), line.size() - name.size() - 1);
		}
		else if(line.startsWith(vid)) {
			curr_vid = line.mid(vid.size(), line.size() - vid.size() - 1).remove("\"");
		}
		else if(line.startsWith(pid)) {
			curr_pid = line.mid(pid.size(), line.size() - pid.size() - 1).remove("\"");
		}
		else if(line.startsWith(volume)) {
			curr_volume = line.mid(volume.size(), line.size() - volume.size() - 1);
		}
	}
	return speaker_info;
}

json Speaker::to_json() const {
	json speaker_status = json {
		{"name", nullptr},
		{"volume", nullptr},
		{"usb_port", nullptr},
	};
	if (!name.has_value() && !volume.has_value() && !usb_port.has_value()) {
		speaker_status["name"] = "Error - Device not found";
		speaker_status["volume"] = "Error - Device not found";
		speaker_status["usb_port"] = "Error - Device not found";
		return speaker_status;
	}
	if (name.has_value()) {
		speaker_status["name"] = name.value();
	}
	if (volume.has_value()) {
		speaker_status["volume"] = volume.value();
	}
	if (usb_port.has_value()) {
		speaker_status["usb_port"] = usb_port.value();
	}
	return speaker_status;
}

json HealthCheckManager::get_system_last_reboot() {
	json result = {
		{"start", nullptr},
		{"shut_down", nullptr},
		{"start_time", nullptr},
		{"shut_down_time", nullptr},
		{"type", nullptr},
	};
	QProcess p;
	p.start("last", QStringList{"--fulltimes", "reboot"});
	if (! p.waitForFinished(process_wait_time_s)) {
		p.kill();
		return result;
	}
	const auto lines = QString(p.readAllStandardOutput()).split('\n', QString::SkipEmptyParts);
	// The (?:...) creates optional non-capturing groups `(?:\\s+still running)?` and `(?:\\s+-\\s+\\w+\\s+(\\w+)\\s+(\\d+)\\s+(\\d+:\\d+:\\d+)\\s+(\\d+)\\s+\\((\\d+:\\d+)\\))` that matches "still running" or last reboot end time and duration if it is present. 
	// This regular expression can match both running and completed reboots.
	QRegExp rx("^reboot\\s+system boot\\s+\\S+\\s+\\w+\\s+(\\w+)\\s+(\\d+)\\s+(\\d+:\\d+:\\d+)\\s+(\\d+)(?:\\s+still running)?(?:\\s+-\\s+\\w+\\s+(\\w+)\\s+(\\d+)\\s+(\\d+:\\d+:\\d+)\\s+(\\d+)\\s+\\((\\d+:\\d+)\\))?$");
	for (int i = 0; i < lines.size(); i++) {
		if (i > 1) { // only need to check the first two lines
			break;
		}
		if (rx.indexIn(lines[i]) > -1) {
			const auto start_month = rx.cap(1).toUpper();
			const auto start_date = rx.cap(2);
			const auto start_time = rx.cap(3);
			const auto start_year = rx.cap(4);
			const auto end_month = rx.cap(5).toUpper();
			const auto end_date = rx.cap(6);
			const auto end_time = rx.cap(7);
			const auto end_year = rx.cap(8);
			const auto duration = rx.cap(9); // the duration will be empty if last reboot is from a power-cycle

			if (i == 0) {
				result["start"]["date"] = "";
				result["start"]["time"] = "";
				result["start_time"] = (QString("%1-%2-%3 %4").arg(start_date).arg(start_month).arg(start_year).arg(start_time)).toStdString();
			} else if (i == 1) {
				result["shut_down"]["date"] = "";
				result["shut_down"]["time"] = "";
				if (duration.isEmpty()) {
					result["shut_down_time"] = "";
					result["type"] = "power_cycle";
				} else {
					result["shut_down_time"] = (QString("%1-%2-%3 %4").arg(end_date).arg(end_month).arg(end_year).arg(end_time)).toStdString();
					result["type"] = "soft_reboot";
				}
			}
		}
	}
	return result;
}

string HealthCheckManager::get_reboot_count() {
	QProcess p;
	p.start("bash", QStringList() << "-c" << "last reboot --since yesterday | grep '^reboot' | wc -l");
	if (! p.waitForFinished(process_wait_time_s)) {
		p.kill();
		return "";
	}
	return p.readAllStandardOutput().trimmed().toStdString();
}

optional<float> HealthCheckManager::get_fps() {
	try {
		return stof(va_heartbeats.new_hb.frames_per_second);
	} catch (const exception& e) {
		return nullopt;
	}
}

NotificationLight HealthCheckManager::get_notification_light_status() {
	NotificationLight notification_light;
	notification_light.usb_port = find_device_usb_port(vidpid_map["notification_light"]);
	try {
		if (!va_heartbeats.new_hb.call_light_status.isEmpty()) {
			notification_light.status = va_heartbeats.new_hb.call_light_status.toStdString();
		}
		if (!va_heartbeats.new_hb.call_light_state.isEmpty()) {
			notification_light.state = va_heartbeats.new_hb.call_light_state.toStdString();
		}
	} catch (const exception & e) {
		return notification_light;
	}
	return notification_light;
}

json NotificationLight::to_json() const {
	json light_status = json {
		{"status", nullptr},
		{"state", nullptr},
		{"usb_port", nullptr},
	};
	if (status.has_value()) {
		light_status["status"] = status.value();
	}
	if (state.has_value()) {
		light_status["state"] = state.value();
	}
	if (usb_port.has_value()) {
		light_status["usb_port"] = usb_port.value();
	}
	return light_status;
}

optional<string> HealthCheckManager::get_virc_status() {
	try {
		if (va_heartbeats.new_hb.virc_status.isEmpty()) {
			return nullopt;
		}
		return va_heartbeats.new_hb.virc_status.toStdString();
	} catch (const exception & e) {
		return nullopt;
	}
}

string HealthCheckManager::get_bluetooth_light_status() {
  return va_heartbeats.new_hb.bluetooth_light_status.toStdString();
}


std::string HealthCheckManager::get_bluetooth_light_firmware() const{
	return va_heartbeats.new_hb.bluetooth_light_firmware.toStdString();
}

std::string HealthCheckManager::get_display_firmware_version()
{
	std::string default_fw_version = "";
	std::filesystem::path filePath = "/home/vst/VirtuSense/VirtuAlert/display_device_info.json";
	if (!std::filesystem::exists(filePath)) {
		return default_fw_version;
	}
	 
	std::ifstream file(filePath);

    // Check if the file was successfully opened
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filePath << std::endl;
        return default_fw_version;
    }

    // Parse the JSON file into a JSON object
    json jsonData;
    try {
        file >> jsonData;
    } catch (const std::exception& e) {
        std::cerr << "Error parsing JSON: " << e.what() << std::endl;
        return default_fw_version;
    }

    // Close the file
    file.close();

    // Extract the "fw_ver" value
    if (jsonData.contains("fw_ver")) {
        std::string fw_ver = jsonData["fw_ver"];
        std::cout << "Firmware Version: " << fw_ver << std::endl;
		return fw_ver;
    } else {
        std::cerr << "fw_ver not found in JSON data." << std::endl;
    }
	return default_fw_version;
}

optional<string> HealthCheckManager::find_device_usb_port(const QString target_vidpid) {
	if (!cpu_type.has_value(), !lsusb_output.has_value() || !lsusb_t_output.has_value()) {
		return nullopt;
	}

	// iterate through the lsusb output to find the device number and its BUS assignment
	optional<int> target_bus_num;
	optional<int> target_device_num;
	const auto lsusb_lines = QString(lsusb_output.value()).split('\n', QString::SkipEmptyParts);
	for (const auto & line : lsusb_lines) {
		QRegExp rx("Bus (\\d{3}) Device (\\d{3}): ID (\\w{4}:\\w{4}) (.*)");
		if (rx.indexIn(line) > -1) {
			// cap(1) = bus, cap(2) = device, cap(3) = vidpid, cap(4) = device name
			if (rx.cap(3) == target_vidpid) {
				target_bus_num = rx.cap(1).toInt();
				target_device_num = rx.cap(2).toInt();
			}
		}
	}
	if (!target_bus_num.has_value() || !target_device_num.has_value()) {
		return "Error - Device not found";
	}

	// iterate through the lsusb -t output to find the port that the device is connected to
	int bus = -1;
	optional<int> port;
	const auto lsusb_t_lines = QString(lsusb_t_output.value()).split('\n', QString::SkipEmptyParts);
	for (const auto & line : lsusb_t_lines) {
		QRegExp bus_rx("/:  Bus (\\d{2})\\.");
		if (bus_rx.indexIn(line) > -1) {
			bus = bus_rx.cap(1).toInt();
		}
		QRegExp port_rx("\\|__ Port (\\d+): Dev (\\d+), If (\\d+), Class=(.*), Driver=(.*), (.*)M");
		if (port_rx.indexIn(line) > -1) {
			// cap(1) = port, cap(2) = device, ...
			if (line.indexOf("|__") == 4) { // only read the root ports
				port = port_rx.cap(1).toInt();
			}
			if (port_rx.cap(2).toInt() == target_device_num.value() && bus == target_bus_num.value()) {
				break;
			}
		}
	}
	if (!port.has_value()) {
		return "Error - Port not found";
	}

	// given bus number and port number, map to the port name
	optional<json> port_map;
	try {
		const auto nuc_type = cpu_type.value().left(5).remove(QRegExp("\\D")); // NUC8 or NUC11 or NUC13
		if (nuc_type == "8") {
			port_map = nuc8_port_map;
		} else if (nuc_type == "11") {
			port_map = nuc11_port_map;
		} else if (nuc_type == "13") {
			port_map = nuc13_port_map;
		}
	} catch (const exception & e) {
		return nullopt; // parsing error
	}
	if (!port_map.has_value()) {
		return "Error - Failed to identify nuc type";
	}

	const string bus_key = "bus_" + to_string(target_bus_num.value());
	const string port_key = "port_" + to_string(port.value());

	if (! (json(port_map.value()).contains(bus_key) && json(port_map.value())[bus_key].contains(port_key))) {
		// Handle the case where the keys do not exist
		return "Error - Failed to map port name";
	}

	return json(port_map.value())[bus_key][port_key];
}

optional<TVStatus> HealthCheckManager::get_tv_serial_port_status() {

	// Check if video call just started
    if (video_call_is_on && !prev_video_call_is_on) {
        prev_video_call_is_on = true;
    }

    // Check if video call just ended
    if (prev_video_call_is_on && !video_call_is_on) {
        next_tv_serial_port_check_ms = now + interval_30s_ms;
        prev_video_call_is_on = false;
    }

	// check tv serial port status every one hour, and do not perform checking if a video call is on
	if (now >= next_tv_serial_port_check_ms && !video_call_is_on) {
		next_tv_serial_port_check_ms = now + interval_30s_ms;

		QProcess p;
		QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
		env.insert ("LD_LIBRARY_PATH", Platform::vst_alert_ld_library_path ());
		p.setProcessEnvironment (env);
		p.start ("installed-version/Alert/VirtuAlertOrbbec", QStringList {
			"--tv-serial-health-check",
		});
		
		if (! p.waitForFinished(process_wait_time_s)) {
			p.kill ();
			return nullopt;
		}
		
		if (p.exitStatus () != QProcess::NormalExit) {
			return nullopt;
		}

		last_tv_status.serial_port_command_rc = p.exitCode ();
		last_tv_status.tv_power_status_response = QString::fromUtf8(p.readAllStandardOutput()).split("\n").last().toInt();
	}
	
	return last_tv_status;
}

optional<string> HealthCheckManager::tv_serial_port_status_to_string(const optional<TVStatus> curr_rc, const TVStatus prev_rc) {
	if (! curr_rc.has_value()) {
		if (!prev_rc.serial_port_command_rc.has_value()) {
			return nullopt;
		}
		return "Error - Failed to get current status. Last status: " + to_string(prev_rc.serial_port_command_rc.value());
	}

	if (!curr_rc.value().serial_port_command_rc.has_value()) {
		return nullopt;
	}

	switch (curr_rc.value().serial_port_command_rc.value()) {
		case 0:
			return "Success";
			break;
		case 1:
			return "Error - Failed to open serial port";
			break;
		case 2:
			return "Error - Empty response from TV";
			break;
		default:
			return "Unkown rc";
			break;
	}
}

optional<string> HealthCheckManager::tv_power_status_to_string(const optional<TVStatus> curr_response, const TVStatus prev_response) {
	if (! curr_response.has_value()) {
		if (!prev_response.tv_power_status_response.has_value()) {
			return nullopt;
		}
		return "Error - Failed to get current status. Last status: " + to_string(prev_response.tv_power_status_response.value());
	}

	if (!curr_response.value().tv_power_status_response.has_value()) {
		return nullopt;
	}

	switch (curr_response.value().tv_power_status_response.value()) {
		case 0:
			return "TV is off";
			break;
		case 1:
			return "TV is on";
			break;
		case -1:
			return "Error - Failed to open serial port";
			break;
		default:
			return "Unkown response";
			break;
	}
}

optional<bool> HealthCheckManager::get_va_crash() {
	QDir dir("/home/vst/VirtuSense/VirtuAlert/VST_SD/virtu_alert_output");
	if (!dir.exists()) {
		return nullopt;
	}
	dir.setNameFilters(QStringList() << "*.txt");
	dir.setFilter(QDir::Files);
	if (!prev_va_crash_count.has_value()) { // first time checking va crash when a new AW instance is created
		prev_va_crash_count = dir.count();
		return false;
	}
	const bool va_crashed = dir.count() > prev_va_crash_count.value();
	prev_va_crash_count = dir.count();
	return va_crashed;
}

Bitrates HealthCheckManager::get_bitrates() {
	Bitrates::BitrateValues download_rates;
	if (!download_bitrate_cache.empty()) {
		const auto [bitrate_min, bitrate_max] = minmax_element(download_bitrate_cache.begin(), download_bitrate_cache.end());
		download_rates = {
			*bitrate_min,
			reduce(download_bitrate_cache.begin(), download_bitrate_cache.end(), 0.0) / download_bitrate_cache.size(),
			*bitrate_max
		};

		download_bitrate_cache.clear();
	}

	Bitrates::BitrateValues upload_rates;
	if (!upload_bitrate_cache.empty()) {
		const auto [bitrate_min, bitrate_max] = minmax_element(download_bitrate_cache.begin(), download_bitrate_cache.end());
		upload_rates = {
			*bitrate_min,
			reduce(upload_bitrate_cache.begin(), upload_bitrate_cache.end(), 0.0) / upload_bitrate_cache.size(),
			*bitrate_max
		};

		upload_bitrate_cache.clear();
	}

	return Bitrates{download_rates, upload_rates};
}

json Bitrates::to_json() const {
	return json{
		{
			"download", {
				{"minimum", download_rates.min},
				{"average", download_rates.min},
				{"maximum", download_rates.min},
			}
		},
		{
			"upload", {
				{"minimum", upload_rates.min},
				{"average", upload_rates.min},
				{"maximum", upload_rates.min},
			}
		},
	};
}

json HealthCheckManager::get_firmware_status(const string & device, const string & installed_firmware) {
	// 1. read from db, get prevous version, current version, last update date
	auto db_prev_firmware = firmware_db.get_from_db("SELECT prev_firmware FROM firmware_status WHERE device = '" + device + "'");
	auto db_curr_firmware = firmware_db.get_from_db("SELECT curr_firmware FROM firmware_status WHERE device = '" + device + "'");
	auto db_last_update_date = firmware_db.get_from_db("SELECT last_update_date FROM firmware_status WHERE device = '" + device + "'");
	// 2. get current installed firmware version by communicating with the device
	// 3. if db_curr != installed: update database, db_prev = db_curr, db_curr = installed, db_last_update_date = new_date
	if (!installed_firmware.empty() && db_curr_firmware != installed_firmware) {
		db_prev_firmware = db_curr_firmware;
		db_curr_firmware = installed_firmware;
		db_last_update_date = QDateTime::currentDateTimeUtc().toString("yyyy_MM_dd").toStdString();
		firmware_db.set_to_db("INSERT OR REPLACE INTO firmware_status(device, prev_firmware, curr_firmware, last_update_date) VALUES('" + device + "', '" + db_prev_firmware + "', '" + db_curr_firmware + "', '" + db_last_update_date + "')");
	}
	// 4. report db_prev, db_curr, db_last_update_data
	return json {
		{"previous_version", db_prev_firmware},
		{"current_version", db_curr_firmware},
		{"last_update_date", db_last_update_date}
	};
}

json HealthCheckManager::poll_firmware_status() {
	// check firmware status every one hour
	if (now >= next_firmware_check_ms) {
		next_firmware_check_ms = now + hourly_interval_ms;
		last_firmware_status = json {
			{"bluetooth_light", get_firmware_status("bluetooth_light", get_bluetooth_light_firmware())},
			{"hardware_watchdog", get_firmware_status("hw_watchdog", hw_watchdog_manager.get_firmware_version())},
			{"display", get_firmware_status("display", get_display_firmware_version())}
		};
	}
	return last_firmware_status;
}

json HealthCheckManager::get_smartctl_data() {
	if (now >= next_smartctl_check_ms) {
		next_smartctl_check_ms = now + hourly_interval_ms;

		QProcess p;
		p.start("sudo", QStringList{"smartctl", "-a", "/dev/nvme0n1"});
		if (! p.waitForFinished(5000)) {
			p.kill();
			return last_smartctl_data;
		}
		const QString result = p.readAllStandardOutput();
		smartctl_logger.line(io_thread, result.toStdString());
		
		const auto lines = result.split('\n', QString::SkipEmptyParts);
		for (int i = 0; i < lines.size(); i++) {
			if (lines[i].contains("Power Cycles")) {
				last_smartctl_data["power_cycles"] = lines[i].split(" ").last().toInt();
			}
			if (lines[i].contains("Unsafe Shutdowns")) {
				last_smartctl_data["unsafe_shutdowns"] = lines[i].split(" ").last().toInt();
			}
		}
	}
	return last_smartctl_data;
}

// **************************************** Not in Used ****************************************
optional<NetworkErrorVector> HealthCheckManager::get_network_error() {
	NetworkErrorVector error_list;
	string path = "/proc/net/dev";
	ifstream file(path);
	if (file.is_open()) {   
		string data = "";
		const int data_size = 16;
		while (file >> data) {
			if (data.find(':') != string::npos) { // start reading an interface info
				if (!data.empty()) {
					data.pop_back();
				}
				NetworkError net_error;
				net_error.interface = data;
				for (int i = 0; i < data_size; i++) {
					file >> data;
					if (i == 2) {   
						net_error.error_receive = stol(data);
					}
					if (i == 10) {
						net_error.error_transmit = stol(data);
					}
				}
				error_list.network_error.push_back(net_error);
			}
		}
		file.close();
	} 
	return error_list;
}

json NetworkErrorVector::to_json() const {
	json j = {};
	for (int i = 0; i < network_error.size(); i++) {
		j["network_error_" + to_string(i)] = json::array({
			{"interface", network_error[i].interface},
			{"error_receive", network_error[i].error_receive},
			{"error_transmit", network_error[i].error_transmit}
		});
	}
	return j;
}

optional<json> HealthCheckManager::get_usb_ports_status() {	
	if (!cpu_type.has_value() || !lsusb_output.has_value() || !lsusb_t_output.has_value()) {
		return nullopt;
	}

	optional<int> usb_bus_num, usbc_bus_num;
	json port_map;
	try {
		const auto nuc_type = cpu_type.value().left(5).remove(QRegExp("\\D")); // NUC8 or NUC11
		if (nuc_type == "8") {
			usb_bus_num = 1;
			usbc_bus_num = 4;
			port_map = nuc8_port_map;
		} else if (nuc_type == "11") {
			usb_bus_num = 3;
			usbc_bus_num = 2;
			port_map = nuc11_port_map;
		}
	} catch (const exception & e) {
		return nullopt; // parsing error
	}
	if (!usb_bus_num.has_value() || !usbc_bus_num.has_value()) {
		return nullopt; // fails to identify nuc type
	}

	const auto device_num_to_name_map = parse_lsusb_output(usb_bus_num.value(), usbc_bus_num.value(), lsusb_output.value());
	if (!device_num_to_name_map.has_value()) {
		return nullopt; // parsing error
	}
	const auto port_json = parse_lsusb_t_output(usb_bus_num.value(), usbc_bus_num.value(), lsusb_t_output.value(), device_num_to_name_map.value());
	if (!port_json.has_value()) {
		return nullopt; // parsing error
	}

	// map the root port names and return
	json port_jaon_value = port_json.value();
	json result;
	int i = 0;
	for (auto& bus_item : port_map.items()) {
		const auto port_type = (i == 0) ? "usb_ports" : "usbc_ports";
		json port_map = bus_item.value();
		for (auto& port_item : port_map.items()) {
			string port_key = port_item.key(); // "port_2", "port_1", etc.
			string port_value = port_item.value(); // "port_front_left_3.0", "nuc11_usbc_1", etc.
			result[port_type][port_value] = port_jaon_value[port_type][port_key];
		}
		i++;
	}
	return result;
}

optional<array<unordered_map<int, string>, 2>> HealthCheckManager::parse_lsusb_output(const int usb_bus_num, const int usbc_bus_num, const QString & lsusb_output) {
	array<unordered_map<int, string>, 2> maps;
	try {
		const auto lines = lsusb_output.split('\n', QString::SkipEmptyParts);
		// qDebug() << lsusb_output << lines;
		for (const auto & line : lines) {
			QRegExp rx("Bus (\\d{3}) Device (\\d{3}): ID (\\w{4}:\\w{4}) (.*)");
			if (rx.indexIn(line) > -1) {
				const int bus = rx.cap(1).toInt();
				const int device_num = rx.cap(2).toInt();
				const auto vidpid = rx.cap(3);
				const auto device_name = rx.cap(4);

				if (bus == usb_bus_num) {
					maps[0][device_num] = (vidpid + " " + device_name).toStdString();
				} else if (bus == usbc_bus_num) {
					maps[1][device_num] = (vidpid + " " + device_name).toStdString();
				}
			}
		}
	} catch (const exception & e) {
		return nullopt;
	}

	return maps;
}

optional<json> HealthCheckManager::parse_lsusb_t_output(
	const int usb_bus_num,
	const int usbc_bus_num,
	const QString & lsusb_t_output, 
	const array<unordered_map<int, string>, 2> & device_map
) {
	QRegExp port_rx("\\|__ Port (\\d+): Dev (\\d+), If (\\d+), Class=(.*), Driver=(.*), (.*)M");
	json result;
	try {
		const auto lines = lsusb_t_output.split('\n', QString::SkipEmptyParts);
		int i = 0;
		while(i < lines.size()) {
			if (lines[i].contains(QString("Bus 0%1.").arg(usb_bus_num))) {
				i++;
				result["usb_ports"] = get_ports_info(i, 4, port_rx, lines, device_map[0], json{});
			} else if (lines[i].contains(QString("Bus 0%1.").arg(usbc_bus_num))) {
				i++;
				result["usbc_ports"] = get_ports_info(i, 4, port_rx, lines, device_map[1], json{});
			}
			i++;
		}
	} catch (const exception & e) {
		return nullopt;
	}
	
	return result;
}

// Pass i by reference, so that the iteration continues from correct position when returns from a recursive call
json HealthCheckManager::get_ports_info(
	int & i,
	const int prev_depth, 
	const QRegExp & port_rx,
	const QStringList & lines,
	const unordered_map<int, string> & device_map,
	json output
) {
	if (!lines[i].contains("|__")) { // reach the end of the current BUS section
		i--; // need to reprocess the current line after return to previous depth
		return output;
	}
	while (i < lines.size()) {
		const int curr_depth = lines[i].indexOf("|__");
		if (curr_depth == prev_depth) { // store the device info of current depth
			if (port_rx.indexIn(lines[i]) != -1) {
				const int port = port_rx.cap(1).toInt();
				const int dev = port_rx.cap(2).toInt();
				output["port_" + to_string(port)]["device_" + to_string(dev)] = device_map.at(dev);
			}
		} else if (curr_depth > prev_depth) { // reach a deeper depth
			if (port_rx.indexIn(lines[i - 1]) != -1) {
				const int parent_port = port_rx.cap(1).toInt();
				output["port_" + to_string(parent_port)]["sub_ports"] = get_ports_info(i, curr_depth, port_rx, lines, device_map, json{});
			}
		} else { // reach the end of current depth, will return to previous depth
			i--; // need to reprocess the current line after return to previous depth
			return output;
		}
		i++;
	}
	return output;
}

// **************************************** Util Functions ****************************************

void HealthCheckManager::log_healthcheck(const json data) {
	if (now >= next_log_ms) {
		next_log_ms = now + hourly_interval_ms;
		logger.line(io_thread, data.dump(4));
	}
}

json HealthCheckManager::run_healthcheck () {
	// Get health check info from:
	// 0. some functions depend on these data
	lsusb_output = Utils::get_lsusb();
	lsusb_t_output = Utils::get_lsusb(QStringList{"-t",});
	if (!cpu_type.has_value()) {
		cpu_type = get_cpu_type();
	}
	// 1. system file
	const auto mem_usage = get_memory_usage();
	const auto cpu_load = get_system_load();
	const auto cpu_usage_percent = cpu_usage.get_cpu_usage();
	const auto sys_temp = get_system_temp(Platform::get());
	const auto wifi_signal = get_wifi_signal();
	const auto bandwidth = get_bandwidth();
	const auto sd_read_only = get_sd_read_only();
	if (!system_image_version.has_value()) {
		system_image_version = get_system_image_version();
	}
	// 2. system command
	const auto camera_status = get_camera_status();
	const auto hdmi_status = get_hdmi_signal();
	const auto speaker_status = get_speaker_status();
	if (!bios_version.has_value()) {
		bios_version = get_bios_version();
	}
	if (!mfr_serial_number.has_value()) {
		mfr_serial_number = get_mfr_serial_number(); // https://virtusense.monday.com/boards/1646667050/pulses/3587607294
	}
	// 3. va heartbeat
	const auto bluetooth_light_status = get_bluetooth_light_status();
	const auto fps = get_fps();
	const auto notification_light = get_notification_light_status();
	const auto virc_status = get_virc_status();
	// 4. va subcommand process
	const auto curr_tv_status = get_tv_serial_port_status();
	const auto tv_power_status = tv_power_status_to_string(curr_tv_status, last_tv_status);
	const auto tv_serial_port_status = tv_serial_port_status_to_string(curr_tv_status, last_tv_status);
	// 5. database
	const auto reboot_success_and_fix = Singleton<RebootReasonMgr>::Instance().get_reboot_info();
	// 6. others
	const auto va_crashed = get_va_crash();
	const auto bitrates = get_bitrates();

	// risky healthchecks (only perform once per HealthCheckManager instance)
	if (! tried_risky_health_checks) {
		tried_risky_health_checks = true;
		kernel_version = get_kernel_version();
		system_last_reboot = get_system_last_reboot(); // system command
	}

	json j = json {
		{"memory_ram_usage", mem_usage.to_json()},
		{"cpu_load", cpu_load.to_json()},
		{"cpu_usage_percent", nullptr},
		{"firmware", poll_firmware_status()},
		{"hw_watchdog_serial_port_status", hw_watchdog_manager.hw_watchdog_serial_port_status_to_string(hw_watchdog_manager.get_hw_watchdog_status())},
		{"hw_watchdog_chip_version", hw_watchdog_manager.get_chip_version()},
		{"hw_watchdog_model_number", hw_watchdog_manager.get_model_number()},
		{"hw_watchdog_uptime", hw_watchdog_manager.get_uptime()},
		{"system_temperature", sys_temp.to_json(Platform::get())},
		{"wifi_strength", nullptr},
		{"sd_read_only", sd_read_only.to_json()},
		{"system_image_version", nullptr},
		{"kernel_version", nullptr},
		{"bios_version", nullptr},
		{"camera_status", camera_status.to_json()},
		{"cpu_type", nullptr},
		{"hdmi_status", nullptr},
		{"speaker_status", speaker_status.to_json()},
		{"system_last_reboot", system_last_reboot},
		{"mfr_serial_number", nullptr},
		{"frames_per_second", nullptr},
		{"notification_light_status", notification_light.to_json()},
		{"virc_status", nullptr},
		{"tv_status", {
			{"power_status", nullptr},
			{"serial_port_status", nullptr},
		}},
		{"reboot_count", get_reboot_count()},
		{"reboot_reason", reboot_reason},
		{"reboot_success_and_fix", reboot_success_and_fix},
		{"va_crashed", nullptr},
    	{"bluetooth_light_status", bluetooth_light_status},
		{"bitrates", bitrates.to_json()},
		{ "network_quality", {
			{"video_call_quality", nullptr},
			{"receive_bandwidth", nullptr},
			{"transmit_bandwidth", nullptr}
		}},
		{"smartctl_data", get_smartctl_data()}
	};

	if (cpu_usage_percent.has_value()) {
		j ["cpu_usage_percent"] = cpu_usage_percent.value();
	}
	if (wifi_signal.has_value()) {
		j ["wifi_strength"] = wifi_signal.value();
	}
	if (bandwidth.has_value()) {
		// Unpack the tuple into the RX and TX string values
		auto [rx_str, tx_str] = bandwidth.value();

		// Convert the RX and TX bandwidth strings back to double for comparison
		double rx_mbps = std::stod(rx_str);
		double tx_mbps = std::stod(tx_str);

		// Add the values to the JSON object as strings
		j["network_quality"]["receive_bandwidth"] = rx_str + " mbps";
		j["network_quality"]["transmit_bandwidth"] = tx_str + " mbps";

		// Check conditions for video call quality based on bandwidth and Wi-Fi strength
		if (wifi_signal.has_value()) {
			int wifi_strength = std::stoi(wifi_signal.value());

			// Check if the Wi-Fi signal strength and bandwidth are below thresholds
			if (wifi_signal.value() != "" && wifi_strength < -65 && (rx_mbps < 3 || tx_mbps < 3)) {
				j["network_quality"]["video_call_quality"] = "Poor network connection, this could affect video call performance.";
			} else if (rx_mbps < 3 || tx_mbps < 3) {
				j["network_quality"]["video_call_quality"] = "Poor network bandwidth, this could affect video call performance.";
			} else if(wifi_signal.value() != "" && std::stoi(wifi_signal.value()) < -65){
				j ["network_quality"]["video_call_quality"] = "Poor Wi-Fi strength detected, this could affect video call performance.";
			} else {
				j ["network_quality"]["video_call_quality"] = "Sufficient network requirements for video call";
			}
		}
	}
	if (system_image_version.has_value()) {
		j ["system_image_version"] = system_image_version.value();
	}
	if (kernel_version.has_value()) {
		j ["kernel_version"] = kernel_version.value();
	}
	if (bios_version.has_value()) {
		j ["bios_version"] = bios_version.value();
	}
	if (cpu_type.has_value()) {
		j ["cpu_type"] = cpu_type.value().toStdString();
	}
	if (hdmi_status.has_value()) {
		j ["hdmi_status"] = hdmi_status.value();
	}
	if (mfr_serial_number.has_value()) {
		j ["mfr_serial_number"] = mfr_serial_number.value();
	}
	if (fps.has_value()) {
		j ["frames_per_second"] = fps.value();
	}
	if (virc_status.has_value()) {
		j ["virc_status"] = virc_status.value();
	}
	if (tv_serial_port_status.has_value()) {
		j ["tv_status"]["serial_port_status"] = tv_serial_port_status.value();
	}
	if (tv_power_status.has_value()) {
		j ["tv_status"]["power_status"] = tv_power_status.value();
	}
	if (va_crashed.has_value()) {
		j ["va_crashed"] = va_crashed.value();
	}

	return prev_healthcheck_result = j;
}

}

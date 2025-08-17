#pragma once

#include <optional>
#include <stdint.h>
#include <string>
#include <thread>

#include <QByteArray>
#include <QString>
#include <QDateTime>

#include "json.hpp"

#include "platform.h"
#include "fsck.h"

class WatchdogConfig;

bool date_is_wrong (const WatchdogConfig & config);
void debug_xml ();
std::string get_build_id (const QString & exeFilename);
void reconfigure ();
int keygen ();
QByteArray readFile (const QString & fn);
int sign_file (const QString & secretKeyFn, const QString & packageFn);
int make_file_unexecutable(const std::string & file_path);
std::optional<bool> check_mount_point_read_only(const std::string ro_str);
int run_fsck(const QString mount_point);

int verify_json_signature (
	const nlohmann::json & sig, 
	const uint8_t * data,
	const ssize_t data_length,
	const QByteArray & publicKeyring
);

int verify_file (const QString & keyFn, const QString & packageFn);

QByteArray get_machine_id ();

std::string readFileToStdString (const QString & name);
std::string readFileToStdString (const QString & name, int64_t limit);
bool writeStdStringToFile (const std::string & path, const std::string & data);
std::optional <size_t> get_file_size (const std::string & path);

// Copy-pasted from AlertTester
std::string string_from_file (const std::string & fn);

int run_utility_command (const QStringList & args);

struct CurlGuard {
	CurlGuard ();
	~CurlGuard ();
};

// A timer with similar functionality to Qt Timer and connect slot.
class Timer {
public:
	Timer() = default;
	~Timer() {
		if (timer_thread.joinable()) {
			timer_thread.join();
		}
	}
	// wait until the timer timeout (single-shot) then execute the callback function in timer_thread
	void start(std::function<void()> callback, const int interval) {
		timer_thread = std::thread([=]() { // capture variables by value by default
			if (interval < 0) {
				return;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(interval));
			callback();
		});
	}
private:
	std::thread timer_thread;
};

namespace Utils {
	using namespace std;
	
	struct DetectedCameras {
		bool azure_kinect = false;
		// orbbec_24
		bool orbbec_astra = false;
		// orbbec_25
		bool orbbec_astra_pro_plus = false;
		vector <string> lines;
		bool ptz_usb = false;
		bool ptz_serial = false;
		bool femto_bolt = false;
		bool femto_mega = false;
		
		bool timed_out = false;

		const bool no_camera_detected () const {
			return ! ((ptz_usb && ptz_serial) || azure_kinect || orbbec_astra || orbbec_astra_pro_plus || femto_bolt || femto_mega);
		}
	};

	class isWhitespace {
		public: bool operator()(unsigned c) {
			if (c == ' ' || c == '\t' || c == '\n' ||
				c == '\r' || c == '\f' || c == '\v') {
				return true;
			} else {
				return false;
			}
		}
	};

	optional<QString> get_lsusb (const QStringList & flag = {});
	DetectedCameras detect_cameras ();
	optional<int> short_month_string_to_int (const QString & month);

	optional<QDateTime> get_last_reboot_time ();
	std::string string_join(const std::vector<std::string> &str_list, const std::string delim);
}

bool video_loopback_exists ();

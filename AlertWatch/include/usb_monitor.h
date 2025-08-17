#pragma once

#include <filesystem>
#include <optional>
#include <QString>
#include <QProcess>
#include "json.hpp"

#include "audio_player.h"
#include "io-thread.h"
#include "logger.h"

using json = nlohmann::json;

using namespace std;

enum class USBUpdaterStatus {
	NotStarted,
	Succeed,
	Failed,
	Ignored,
	Error,
	InProgress,
};

class USBMonitor {
public:
    USBMonitor(const bool last_run_updated_from_usb, const QString & serial_number, const QString & delta_log_path, IoThread & input_io_thread, AudioPlayer & audio_player);
	~USBMonitor() {};

	const bool usb_updater_connected() const {
		return usb_updater_repo != "";
	};
	const bool get_enable_sync_vstsd() const {
		return enable_sync_vstsd;
	};
	const QString get_usb_updater_repo() const {
		return usb_updater_repo;
	};

	bool last_run_updated_from_usb = false;
	int num_compressed_files = 0;
	int num_files_to_compress = 0;

	int count_files_and_dirs(const QString & path);
	int find_usb_updater();
	void log(const string & log);
	void log_and_play_audio(const string & log, const EAudio & audio);
	void play_updater_status_audio();
	void write_hb_json(const QByteArray & input_data);
	void exit_usb_updater();
	void remove_files(const QString & directory_path, const QString & filter);
	void reset_update_progress();
	void update_progress(const QString & progress);
	optional<QString> get_string_from_json(const QString & source_dir, const string & key);

	DayLogger local_logger = DayLogger("", "_usb_updater.txt");
	DayLogger usb_logger = DayLogger("", "_usb_updater.txt");

	USBUpdaterStatus version_update_status = USBUpdaterStatus::NotStarted;
	USBUpdaterStatus settings_update_status = USBUpdaterStatus::NotStarted;

	string updater_status_to_string(USBUpdaterStatus s) {
		switch (s) {
			case USBUpdaterStatus::NotStarted:
				return "NotStarted";
			case USBUpdaterStatus::Succeed:
				return "Succeed";
			case USBUpdaterStatus::Failed:
				return "Failed";
			case USBUpdaterStatus::Ignored:
				return "Ignored";
			case USBUpdaterStatus::Error:
				return "Error";
			case USBUpdaterStatus::InProgress:
				return "InProgress";
			default:
				return "Error";
		}
	}

	USBUpdaterStatus string_to_updater_status(string s) {
		if (s == "NotStarted") {
			return USBUpdaterStatus::NotStarted;
		} else if (s == "Succeed") {
			return USBUpdaterStatus::Succeed;
		} else if (s == "Failed") {
			return USBUpdaterStatus::Failed;
		} else if (s == "Ignored") {
			return USBUpdaterStatus::Ignored;
		} else if (s == "Error") {
			return USBUpdaterStatus::Error;
		} else if (s == "InProgress") {
			return USBUpdaterStatus::InProgress;
		} else {
			return USBUpdaterStatus::Error;
		}
	}
private:
	const int umount_max_attempts = 3;
	const QString usb_mount_dir_path = "/media/vst";
	const filesystem::path updater_progress_temp_write_file = "/tmp/updater_progress_write.txt";
	const filesystem::path updater_progress_temp_read_file = "/tmp/updater_progress_read.txt";
	
	QString nuc_serial_number = "";
	QString usb_updater_repo = "";
	QString usb_updater_id = "";
	bool enable_sync_vstsd = false;
	qint64 prev_dir_count = 0;
	optional<QString> expected_version;

	AudioPlayer & audio_player;
	IoThread & io_thread;
	
	int iterate_usb_mount_dir();
	int is_usb_updater(const QString & target_dir);
};

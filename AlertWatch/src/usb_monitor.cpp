#include "usb_monitor.h"

#include <iostream>
#include <fstream>
#include <sys/stat.h>

#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>

#include "utils.h"

USBMonitor::USBMonitor(
	const bool last_run_updated_from_usb,
	const QString & serial_number, 
	const QString & delta_log_path,
	IoThread & input_io_thread,
	AudioPlayer & audio_player
) : last_run_updated_from_usb(last_run_updated_from_usb),
	io_thread(input_io_thread),
	audio_player(audio_player)
{
	// set serial number
	nuc_serial_number = serial_number;
	// initilize USB connections count
	QDir usb_mount_dir(usb_mount_dir_path);
	if (usb_mount_dir.exists()) {
		prev_dir_count = usb_mount_dir.count();
	} else {
		qDebug() << "USB mount root dir '/media/vst' does not exist";
	}
	// set local logger path
	local_logger.reset_path(delta_log_path);
}

int USBMonitor::find_usb_updater() {
	QDir usb_mount_dir(usb_mount_dir_path);
	if (!usb_mount_dir.exists()) {
		qDebug() << "USB mount root dir '/media/vst' does not exist";
		return 1;
	}
	
	int exit_code = 0;
	// qDebug() << "USB connection count: " <<  prev_dir_count << " " << usb_mount_dir.count();
	if (prev_dir_count <= usb_mount_dir.count()) { // The "==" case is intend to hanle the device mount lag. 
		if (prev_dir_count < usb_mount_dir.count()) {
			// detect new device connection 
			qDebug() << "Detect new connections in USB mount dir";
			// (device is not mount yet when the new connection first detected. Attemping to get expected_version will fail)
		}
		// try to find a usb-updater
		if (usb_updater_repo == "") { // prevent iterating usb updater multiple times while connected
			exit_code = iterate_usb_mount_dir();
		} else if (usb_updater_repo == "UNSET") {
			exit_code = 2; // XIBLEW4L if umount process failed, AW won't go through the whole process again
		}
	} else {
		// detect device disconnection, check if is the prev-connected USB-updater
		QDir usb_updater_dir(usb_updater_repo);
		if(!usb_updater_dir.exists()) {
			exit_code = 1;
			// CQFBV6MH Reset update status when disconnected an usb-updater
			settings_update_status = USBUpdaterStatus::NotStarted;
			version_update_status = USBUpdaterStatus::NotStarted;
			// usb_logger won't get this logged, because it should alreay disconnected to the system at this point
			local_logger.line(io_thread, "TTE6EI6Q disconnected USB-updater " + usb_updater_id.toStdString());
		}
	}
	// update connection count
	prev_dir_count = usb_mount_dir.count();

	if (exit_code == 1) {
		last_run_updated_from_usb = false;
		usb_updater_repo = "";
		// CQFBV6MH Reset update status when disconnected an usb-updater
		settings_update_status = USBUpdaterStatus::NotStarted;
		version_update_status = USBUpdaterStatus::NotStarted;
	}

	return exit_code;
}

void USBMonitor::log(const string & log) {
	local_logger.line(io_thread, log);
	usb_logger.line(io_thread, log);
}

void USBMonitor::log_and_play_audio(const string & log, const EAudio & audio) {
	this->log(log);
	audio_player.PlayAudio(audio);
}

void USBMonitor::play_updater_status_audio() {
	switch (settings_update_status) {
		case USBUpdaterStatus::Succeed:
			audio_player.PlayAudio(EAudio::settings_applied);
			break;
		case USBUpdaterStatus::Failed:
			audio_player.PlayAudio(EAudio::update_failed);
			break;
		case USBUpdaterStatus::Ignored:
			audio_player.PlayAudio(EAudio::no_changes_applied);
			break;
		default:
			audio_player.PlayAudio(EAudio::none_audio);
			break;
	}
	switch (version_update_status) {
		case USBUpdaterStatus::Succeed:
			audio_player.PlayAudio(EAudio::update_complete);
			break;
		case USBUpdaterStatus::Failed:
			audio_player.PlayAudio(EAudio::update_failed);
			break;
		case USBUpdaterStatus::Ignored:
			audio_player.PlayAudio(EAudio::no_changes_applied);
			break;
		default:
			audio_player.PlayAudio(EAudio::none_audio);
			break;
	}
}

int USBMonitor::iterate_usb_mount_dir() {
	QDirIterator it(usb_mount_dir_path, QDir::Dirs | QDir::NoDotAndDotDot); // only include dirs in iteration
	while (it.hasNext()) {
		const QString dir = it.next();
		return is_usb_updater(dir);
	}
	return 1; // handle the case that usb_mount_dir is empty
}

// precondition: target_dir is a dir path string
int USBMonitor::is_usb_updater(const QString & target_dir) {
	const QString updater_setting_file_name = "usb_updater_config.json";
	QDir usb_dir(target_dir);
	if (! usb_dir.exists(updater_setting_file_name)) {
		return 1;
	}
	if (! last_run_updated_from_usb) {
		update_progress("USB Updater Detected");
	}
	usb_updater_repo = target_dir; // set usb_updater_repo
	// get usb_updater_id
	const auto usb_updater_id_value = get_string_from_json(updater_setting_file_name, "id");
	usb_updater_id = usb_updater_id_value == nullopt ? "" : usb_updater_id_value.value();
	// get enable_sync_vstsd flag, default to false (do not sync VST_SD directory)
	const auto enable_sync_vstsd_value = get_string_from_json(updater_setting_file_name, "enable_sync_vstsd");
	const auto enable_sync_vstsd_str = enable_sync_vstsd_value == nullopt ? "" : enable_sync_vstsd_value.value();
	enable_sync_vstsd = (enable_sync_vstsd_str.toLower() == "true");
	
	// set up usb logger
	const auto usb_logs_dir = usb_updater_repo + "/usb-updater-logs/" + nuc_serial_number;
	QDir dir(usb_logs_dir);
	if (! dir.exists()) {
		if (! dir.mkpath(usb_logs_dir)) { // create dest dir if it doesn't exist
			cerr << "Failed to create dest dir in usb-updater for logs" << endl;
		}
	}
	usb_logger.reset_path(usb_logs_dir);

	log_and_play_audio("2WKFVYSM connected to USB-updater " + usb_updater_id.toStdString(), EAudio::usb_updater_detected);
	audio_player.PlayAudio(EAudio::system_updating);

	// set usb filesystem permissions 
	// 7: '111' owner has full read, write and execute permission
	// 5: '101' group has read and excute permission but not write permission
	// 5: '101' others have read and excute permission but not write permission
	if (chmod(usb_updater_repo.toStdString().c_str(), 755) == 1) {
		local_logger.line(io_thread, "4IAX3JEM Failed to give write permission to " + usb_updater_repo.toStdString());
		usb_logger.line(io_thread, "4IAX3JEM Failed to give write permission to " + usb_updater_repo.toStdString());
	}

	return 0;
}

optional<QString> USBMonitor::get_string_from_json(const QString & sub_source_path, const string & key) {
	const auto dest = usb_updater_repo + "/" + sub_source_path;

	ifstream config(dest.toUtf8().toStdString());
	if (! config.is_open()) {
		cerr << "Fail to open USB updater file: " << dest.toUtf8().toStdString() << endl;
		return nullopt;
	}

	json jsonData;
	try{
		config >> jsonData;
		config.close();
	} catch(const exception & e) {
		cerr << "Invalid file: " << e.what() << endl;
		return nullopt;
	}
	if (! jsonData.contains(key)) {
		cerr << "Fail to find key: " << key << endl;
		return nullopt;
	}

	try {
		// for loading ASC_Reply string
		if (jsonData[key].is_object()) {
			return QString::fromStdString(jsonData[key].dump());
		}
		// for loading expected_version string
		return QString::fromStdString(jsonData[key]);
	} catch(const exception & e) {
		cerr << "Invalid value: " << e.what() << endl;
		return nullopt;
	}
}

void USBMonitor::write_hb_json(const QByteArray & input_data) {
	const auto hb_json = input_data.toStdString();

	const auto dest = usb_updater_repo + "/alert-config-reports/" + nuc_serial_number + ".json";
	const auto temp_dest = dest + ".temp";
	{
		ofstream f;
		f.open(temp_dest.toUtf8().toStdString(), ofstream::binary);
		f.write(hb_json.data(), hb_json.size());
	}
	
	rename (
		temp_dest.toUtf8().constData(),
		dest.toUtf8().constData()
	);

	// qDebug() << "Wrote ACS report to USB-Updater";
}

void USBMonitor::exit_usb_updater() {
	// Sync effective settings file to usb-updater-drive
	QProcess sync_effected_settings_process;
	sync_effected_settings_process.start("cp", QStringList {"-f", "/home/vst/VirtuSense/VirtuAlert/alert_watch_persistent/cloud_config.json", usb_updater_repo + "/last_effective_settings/" + nuc_serial_number + ".json",});
	if (!sync_effected_settings_process.waitForFinished(5000)) {
		log("Copy effective settings file timeout");
		sync_effected_settings_process.kill();
	} else {
		if (sync_effected_settings_process.exitStatus() == QProcess::NormalExit && sync_effected_settings_process.exitCode() == 0) {
			log("Successfully copied effective settings file");
		} else {
			log("Failed to copy effective settings file. " + sync_effected_settings_process.readAllStandardError().toStdString());
		}
	}
	play_updater_status_audio();
	// Auto umount usb-updater-drive
	for (int attempt = 0; attempt < umount_max_attempts; ++attempt) {
		QProcess umount_process;
		umount_process.start("umount", QStringList {usb_updater_repo,});
		if (!umount_process.waitForFinished(5000)) {
			log("auto umount USB-updater timeout: " + usb_updater_repo.toStdString());
			umount_process.kill();
		} else {
			if (umount_process.exitStatus() == QProcess::NormalExit && umount_process.exitCode() == 0) {
				log_and_play_audio("Q2KUMSSG auto umount USB-updater " + usb_updater_repo.toStdString(), EAudio::remove_usb);
				break;
			} else {
				log("5ZYSZMCH failed to auto umount USB-updater " + usb_updater_repo.toStdString() + umount_process.readAllStandardError().toStdString());
			}
		}
	}
	// XIBLEW4L Set a place holder for usb_updater_repo, so that if the umount process failed, AW won't go through the whole process again
	usb_updater_repo = "UNSET";
	// CQFBV6MH Reset update status when disconnected an usb-updater
	settings_update_status = USBUpdaterStatus::NotStarted;
	version_update_status = USBUpdaterStatus::NotStarted;
	// update progress to VA
	update_progress("Remove USB Updater");
}

void USBMonitor::remove_files(const QString & directory_path, const QString & filter) {
    QDir dir(directory_path);
	// Set the filter to list only files
    dir.setFilter(QDir::Files);
	// Set file name filter. e.g. file*.txt = [file1.txt, file2.txt, file3.txt, ..]
    QStringList filters;
    filters << filter;
    dir.setNameFilters(filters);
    // List all matched files in the directory and remove them one by one
    QFileInfoList fileList = dir.entryInfoList();
    foreach (const QFileInfo &fileInfo, fileList) {
        QFile file(fileInfo.absoluteFilePath());
        // Remove the file and check if the removal was successful.
        if (!file.remove()) {
            log("Unable to remove file: " + file.fileName().toStdString());
        } else {
            log("Removed file: " + file.fileName().toStdString());
        }
    }
}

void USBMonitor::reset_update_progress() {
	try {
		filesystem::remove(updater_progress_temp_read_file);
		filesystem::remove(updater_progress_temp_write_file);
	} catch (filesystem::filesystem_error & e) {
		log(e.what());
	}
}

void USBMonitor::update_progress(const QString & progress) {
	ofstream file(updater_progress_temp_write_file, ios::trunc); // trunc flag clears exist content within the file
	if (file.is_open()) {
		file << progress.toStdString();
		file.close();
		// Copy the temp file to another file to avoid partial read by VA
        try {
			filesystem::copy_file(updater_progress_temp_write_file, updater_progress_temp_read_file, filesystem::copy_options::overwrite_existing);
		} catch (filesystem::filesystem_error & e) {
            log(e.what());
        }
    } else {
        log("Could not open updater_progress_temp_write_file for writing");
    }
}

int USBMonitor::count_files_and_dirs(const QString & path) {
	QDir dir(path);
	int count = 0;
	QDirIterator itr(path, QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
	while (itr.hasNext()) {
		itr.next();
		count++;
	}
	return count;
}

#include "watchdog.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QDomDocument>
#include <QElapsedTimer>
#include <QFile>
#include <QThread>

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sodium.h>
#include <string>
#include <sstream>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include "base64.h"
#include "heartbeat.h"
#include "launch-options.h"
#include "logger.h"
#include "microphone.h"
#include "network.h"
#include "persistent-metrics.h"
#include "ping-server.h"
#include "system-info.h"
#include "system-updates.h"
#include "singleton.h"
#include "http_request.h"

using nlohmann::json;
using std::ofstream;
using std::optional;
using std::string;
using namespace std;

WatchdogState::WatchdogState ():
	machine_id (::get_machine_id ())
{}

const QByteArray & WatchdogState::get_machine_id () const {
	return machine_id;
}

// Prefer alertwatch_monotonic_time over this
qint64 system_monotonic_time () {
	QElapsedTimer t;
	t.start ();
	return t.msecsSinceReference ();
}

QByteArray get_idle_heartbeat (const WatchdogConfig & config) {
	// TODO: Use real XML lib. Qt has one somewhere.
	return QString ("<heartbeat time=\"%1\" serialNumber=\"%2\" type=\"idle\" frames=\"0\" client_time=\"0\"/>")
	.arg (QDateTime::currentDateTime ().toString ("yyyy-MM-dd HH:mm:ss"))
	.arg (config.serial_number)
	.toUtf8 ();
}

// Only called from the constructor, random every time
QString make_instance_id () {
	uint32_t random_id = 0;
	{
		QFile urandom ("/dev/urandom");
		urandom.open (QFile::ReadOnly);
		urandom.read ((char *)&random_id, sizeof (random_id));
	}
	return QString::number (random_id);
}

/// Tries to arm the relauncher, returns true if the relauncher is now armed or
/// was already armed.

bool Watchdog::arm_relauncher () {
	if (config.be_kiosk) {
		// AlertWatchKiosk doesn't need the relauncher script.
		// It uses systemd for auto-start, which does the same thing but much better
		return true;
	}
	
	if (armed_relauncher)
	{
		return true;
	}
	
	const QString script ("installed-version/AlertWatch/relaunch-alertwatch.bash");
	
	if (! QFile::exists (script)) {
		cerr << "JIE2XRFN relauncher script doesn't exist" << endl;
		return false;
	}
	
	const QStringList args = {
		script,
	};
	if (! QProcess::startDetached ("bash", args))
	{
		return false;
	}
	
	armed_relauncher = true;
	
	return true;
}

Watchdog::Watchdog (
	const LaunchOptions & lo,
	const WatchdogConfig & c, 
	const WatchdogConfig & ic,
	const Logger & l
) : QObject (nullptr),
	launch_options (lo),
	initial_config (ic),
	config (c),
	state (),
	logger (l),
	io_thread (IoThreadConfig {
		config.simulated_io_slowdown_ms, 
		100, 
		config.sdcard_data_path.toUtf8 ().toStdString (),
		config.sdcard_config_path.toUtf8 ().toStdString ()
	}),
	delta_logger (config.delta_log_path),
	audio_logger (config.delta_log_path, "_audio.txt"),
	camera_logger (config.delta_log_path, "_camera.txt"),
	hang_logger (config.delta_log_path + "/hangs", "_aw.txt"),
	healthcheck_logger (config.delta_log_path, "_health_check.txt", config.enable_internet_less_va ? LOG_DEBUG : LOG_NONE),
	hw_watchdog_logger(config.delta_log_path, "_hw_watchdog.txt"),
	lsusb_logger(config.delta_log_path, "_lsusb.txt"),
	microphone_logger (config.delta_log_path, "_microphone.txt"),
	speaker_logger (config.delta_log_path, "_speaker.txt"),
	netstat_logger (config.delta_log_path, "_netstat.txt"),
	video_call_logger(config.delta_log_path, "_video_call.txt"),
	wifi_logger (config.delta_log_path + "/wifi_logs", "_wifi.txt", config.enable_internet_less_va ? LOG_NONE : LOG_DEBUG),
	notif_light_logger (config.delta_log_path, "_notif_light_connection.txt"),
	heartbeat_curl_logger (config.hb_curl_log_path, "_heartbeat.txt"),
	smartctl_logger (config.delta_log_path + "/smartctl_logs", "_smartctl.txt"),

	instance_id (make_instance_id ()),
	last_run (),
	
	alertwatch_launch_time (system_monotonic_time ()),
	alertwatch_heartbeat_send_time (-1),
	last_heartbeat_reply_time (-1),
	last_config_reply_time (-1),
    last_nm_restart_time (-1),
	last_heartbeat_succeeded (false),
	
	server_wants_alert_on (false),
	server_wants_sshd_on (false),
	patient_admitted_delta (false),
	config_change_delta (false),
	stop_alert_flag(false),
	dynamic_settings (),
	
	need_to_disable_numpads (false),
	disable_numpads_process (),
	
	curl_heartbeat_handle (),
	update_curl (config.update_poll_interval, config.update_poll_interval),
	config_curl (config.config_timeout, config.config_interval),
	healthcheck_curl (config.healthcheck_poll_interval, config.healthcheck_poll_interval),

	audio_player (io_thread, audio_logger),
	usb_monitor (last_run.updated_from_usb, config.serial_number, config.delta_log_path, io_thread, audio_player),
	hw_watchdog_manager (io_thread, healthcheck_logger),
	healthcheck_manager (io_thread, healthcheck_logger, smartctl_logger, config.firmware_db_path.toStdString(), hw_watchdog_manager),
	wifi_manager (io_thread, wifi_logger),
	
	heartbeatReplyBuffer (),
	
	last_curl_code (),
	last_http_code (),
	
	notification_server_expected_version (),
	update_server_expected_version (),
	usb_updater_expected_version (),
	
	actual_version (get_actual_alert_version_name ()),
	
	updater_process (),
	updating_version (),
	updater_launch_time (-1),
	
	got_minimum_date (false),
	
	last_status (),
	metrics (),
	next_hourly_status_ms (0),
	next_daily_status_ms (0),
	
	local_config_mtime (QFileInfo ("watchdog-config-local.json").lastModified ()),
	dynamic_settings_expiration (
		config.dynamic_settings_expiring_filename, 
		alertwatch_monotonic_time ()
	), 
	chromium (config.chromium_subprocess, io_thread, video_call_logger),
	api_key_manager (config, state.get_machine_id ()),
	api_key_manager_notifications (config.key_rotation_2),
	disable_remote (false),
	last_monotonic (0)
{

	{
		auto line = delta_logger.inner.format ("", QDateTime::currentDateTimeUtc ());
		io_thread.enqueue_delta_line (std::move (line));
	}
	
	if (! arm_relauncher ()) {
		qDebug() << "UYF4MIVH Couldn't arm relauncher, AlertWatch will not relaunch if it crashes";
	}
	
	try_reload_cloud_config ();

	if (config.enable_display) {
		initialize_auth_key ();
	}

	switch (config.get_sensor_reset_caution ()) {
		case SensorResetCaution::Never:
			decision_input.sensor_is_ready = true;
			break;
		default:
			break;
	}
	
	// At this point, Previous run info is stored in last_run, Create a new instance current_run to reset alert-watch-last-run file
	{
		LastRun current_run;
		current_run.existed = true;
		current_run.version = actual_version.toUtf8 ().toStdString ();
		current_run.instance_id = instance_id.toUtf8 ().toStdString ();
		current_run.write ();
	}
	
	// Actual constructor starts here - I'm trying to do as much as possible in the initializers
	logger.write_line_q ("Overall version = " + actual_version);
	logger.write_line ("Machine ID = " + state.get_machine_id ().toStdString ());
	logger.write_line_q ("Instance id = " + instance_id);
	logger.write_line ("AW on-time hours = " + std::to_string (PersistentMetrics::aw_ontime_read ("bogus", 0) / 3600000));
	
	camera_logger.line (io_thread, "JGI7KZII AW start camera log");

	// connect to usb-updater here if possible, so that usb_monitor.usb_logger can work properly
	usb_monitor.find_usb_updater();

	// perform the very first healthcheck
	const auto inital_healthcheck_result = perform_healthcheck();

    reset_notification_light (false, false); // turn off the light by default

    connect (&timer, SIGNAL (timeout ()), this, SLOT (timer_timeout ()));
	connect (&alert_process, SIGNAL (finished (int, QProcess::ExitStatus)), this, SLOT (alert_process_finished (int, QProcess::ExitStatus)));
	
	connect (&disable_numpads_process, SIGNAL (finished (int, QProcess::ExitStatus)), this, SLOT (disable_numpads_process_finished (int, QProcess::ExitStatus)));
	
	connect (&reset_sensor_process, SIGNAL (finished (int, QProcess::ExitStatus)), this, SLOT (reset_sensor_process_finished (int, QProcess::ExitStatus)));
	
	connect (&sync_vst_sd_process, SIGNAL (finished (int, QProcess::ExitStatus)), this, SLOT (sync_vst_sd_process_finished (int, QProcess::ExitStatus)));
	connect (&sync_vst_sd_process, SIGNAL (readyReadStandardError ()), this, SLOT (sync_vst_sd_process_output_ready ()));

	if (config.show_numpad_debug) {
		disable_numpads_process.setProcessChannelMode (QProcess::ForwardedChannels);
	}
	
	update_curl.curl ().set (CURLOPT_CAINFO, "installed-version/AlertWatch/cacert.pem");
	// config_curl.curl ().set (CURLOPT_CAINFO, "installed-version/AlertWatch/cacert.pem");
	
	//const SystemInfo hourly_info (config.sdcard_data_path.toUtf8 ().toStdString (), 0);
	
	get_status (last_status, QDateTime::currentDateTimeUtc ());
	io_thread.enqueue_delete_old_logs (config.log_deleter);
	
	// Note down the reason why we started
	const PersistentMetrics::StartReason reason = decide_start_reason ();
	persistent_metrics = PersistentMetrics::count_start_reason (reason);
	
	switch (reason) {
		case PersistentMetrics::StartReason::Manual:
			logger.write_line ("6E47TWCB INFO: StartReason::Manual");
			break;
		case PersistentMetrics::StartReason::PowerOn:
			logger.write_line ("NVSMYVRR INFO: StartReason::PowerOn");
			break;
		case PersistentMetrics::StartReason::Relaunched:
			logger.write_line ("4HIETFRD INFO: StartReason::Relaunched");
			if (last_run.updated_from_usb) {
				usb_monitor.log("DQ25BOFO System finished to update and now restarted in a new version");
				usb_monitor.version_update_status = USBUpdaterStatus::Succeed;
				// Get the settings_update_status from last_run as well
				usb_monitor.settings_update_status = usb_monitor.string_to_updater_status(last_run.settings_update_status);
			}
			break;
		case PersistentMetrics::StartReason::UpdatedFromOldVersion:
			logger.write_line ("BMLXETSF INFO: StartReason::UpdatedFromOldVersion");
			break;
		default:
			logger.write_line ("LF6C6BEA WARN: Unknown start reason");
			break;
	};
	
	// Delete the heartbeat file so we won't send a stale one from a previous run
	QFile::remove (config.heartbeat_filename);
	
	if (config.enable_auto_flirc_config) {
		configure_remote_process.setWorkingDirectory ("installed-version/AlertWatch/configure_flirc");
		
		if (config.show_flirc_debug) {
			configure_remote_process.setProcessChannelMode (QProcess::ForwardedChannels);
		}
		else {
			configure_remote_process.setProcessChannelMode (QProcess::SeparateChannels);
		}
		
		configure_remote_process.start ("/usr/bin/env", {"bash", "configure_remote.bash", config.remote_config});
		
		if (! config.show_flirc_debug) {
			configure_remote_process.closeReadChannel (QProcess::StandardOutput);
			configure_remote_process.closeReadChannel (QProcess::StandardError);
		}
	}
	
	// Load the notifications server's API key
	
	if (config.key_rotation_2.enable) {
		api_key_manager_notifications.open (state.get_machine_id ());
	}
	
	for (const auto thresh: {
		125,
		250,
		500,
		1000,
		2000,
		4000,
		8000,
	}) {
		metrics.heartbeat_histo.add_bucket (thresh);
	}
	
	last_status.set (EStatusField::DropbearIsOn, false);
	
	update_astra_bad ();
	
	if (Platform::reset_kinect_at_startup ()) {
		// Check for attached Kinects on NUC platform
		// Other cameras can go in this block when we support them
		
		QProcess p;
		p.start ("AzureKinectFirmwareTool", QStringList {
			"-l"
		});
		
		if (p.waitForFinished (10000)) {
			QByteArray devices;
			
			while (true) {
				const QByteArray line = p.readLine (256);
				if (line.isEmpty ()) {
					break;
				}
				
				if (line.contains ("Device")) {
					devices += line;
				}
			}
			
			last_status.set (EStatusField::KinectStartup, devices);
		}
		else {
			last_status.set (EStatusField::KinectStartup, "Err (timed out)");
		}
	}
	
	if (Platform::create_sdcard_symlink ()) {
		// Try to make a symlink for the SD card so PTTH can see it in the
		// same place on all systems
		
		const QStringList args {
			"--symbolic",
			"--no-target-directory",
			"/media/ubuntu/VST_SD",
			"VST_SD",
		};
		QProcess::startDetached ("ln", args);
	}
	
	{
		const QStringList args {
			"--symbolic",
			"--no-target-directory",
			"/run/virtualert",
			"run_virtualert",
		};
		QProcess::startDetached ("ln", args);
	}
	
	QFile::link ("/usr/local/share/ca-certificates/", "alert_watch_persistent/ca-certificates");
	
	const auto has_sudo = SystemUpdates::has_passwordless_sudo ();
	switch (has_sudo) {
		case SystemUpdates::Status::Installed: {
			// logger.write_line ("NGSXSYDG INFO Password-less sudo is available");
			
			const auto rc = SystemUpdates::install (logger, config, reason, inital_healthcheck_result["cpu_type"]);
			if (rc == SystemUpdates::Status::Installed) {
				logger.write_line ("UWFKVKNX INFO All known system updates installed");
			}
			else {
				logger.write_line ("7YVPRGKY WARN At least one system update failed to install");
			}
		}break;
		case SystemUpdates::Status::NotInstalled:
			logger.write_line ("VHNNPIHT Password-less sudo is NOT available, can't install system updates");
			break;
		case SystemUpdates::Status::Error:
			logger.write_line ("Warn L5V2MJTX: Can't tell if we have password-less sudo, can't install system updates");
			break;
	}
	
	{
		const auto path = config.delta_log_path + "/mount.txt";
		
		QProcess p;
		p.setStandardOutputFile (path);
		p.start ("mount");
		p.waitForFinished (10 * 1000);
	}
	
	// Assert control over timezone, system-wide TLS certs, etc.
	tick_system_control ();
	
	// TODO: Random heartbeat offset here
	const auto random_offset = randombytes_uniform (config.heartbeat_interval);
	QThread::msleep (random_offset);
	
	// hang_logger.line (io_thread, "started");
	
	//logger.write_line ("Entering main loop.");
	timer.setInterval (config.heartbeat_interval);
	timer.start ();
	timer_timeout ();


	// create cancelled kinect virtual microphone
	VirtuSense::Microphone::Settings s;
	error_codes.microphone = VirtuSense::Microphone::setup (io_thread, microphone_logger, s);
	error_codes.speaker = VirtuSense::Speaker::setup (io_thread, speaker_logger);

	// update_display ();
}

Watchdog::~Watchdog () {
	io_thread.join (2000);
	io_thread.join (2000);
	reset_light_process.terminate ();
}

int64_t Watchdog::alertwatch_monotonic_time () const {
	return system_monotonic_time () - alertwatch_launch_time;
}

bool Watchdog::alert_should_be_on () const {
	if (config.stand_down) {
		return false;
	}
	
	if (error_codes.astra_bad) {
		return false;
	}
	
	// The server doesn't want Alert on, and neither does our config
	
	if (! server_wants_alert_on && ! config.always_on) {
		return false;
	}
	
	if (exiting) {
		// Don't start Alert while self-updating or rebooting or something.
		return false;
	}
	
	// Yield to the QR scanner
	if (qr_process.state () != QProcess::NotRunning) {
		return false;
	}
	
	return true;
}

bool Watchdog::update_display () {
	std::cout << "alert_should_be_on () --> " << alert_should_be_on ()
			  << "alert_process.state () == QProcess::NotRunning -->" << alert_process.state () << std::endl;
	if (alert_should_be_on () && alert_process.state () == QProcess::NotRunning && config.enable_display) {
		std::cout << "Sending signal AW ==> DISPLAY : " << std::endl;
		const int serial_port_number = configure_serial_port ();

		std::string default_inactive_screen_request
			= R"({"jsonrpc":"2.0","method":"set_state","params":{"screen":2,"bms":2,"audio":1,"vol":2,"lang":1,"mode":1,"syserr_title":"Error 42: Device Disconnected","room_number":"000"},"id":2})";
		const ssize_t bytesWritten = write (
			serial_port_number,
			default_inactive_screen_request.c_str (),
			default_inactive_screen_request.length ());

		close (serial_port_number);
	}
	return true;
}

int Watchdog::configure_serial_port () {
	const int serialPortNumber = open (serialPortName.c_str (), O_RDWR | O_NOCTTY | O_NDELAY);

	if (serialPortNumber == -1) {
		// log ("644UI5OT: Error opening serial port");
		return -1;
	}

	// log ("ESVP5VO5: Serial Port Open -Successful");

	struct termios tty;
	memset (&tty, 0, sizeof (tty));
	if (tcgetattr (serialPortNumber, &tty) != 0) {
		// log ("6T5BMTB6: Error getting serial port attributes");
		return -1;
	}

	cfsetospeed (&tty, B115200);
	cfsetispeed (&tty, B115200);

	tty.c_cc[VMIN] = 1;	 // Read at least one character
	tty.c_cc[VTIME] = 5; // 0.5 seconds read timeout

	tty.c_cflag = (tty.c_cflag & ~CSIZE) | CS8; // 8-bit characters
	tty.c_iflag = IGNPAR;						// Ignore parity errors
	tty.c_oflag = 0;							// Raw output
	tty.c_lflag = 0;							// No signaling chars, no echo, no canonical processing

	if (tcsetattr (serialPortNumber, TCSANOW, &tty) != 0) {
		// log ("KW6J4XSW: Error setting serial port attributes");
		return -1;
	}
	std::cout << "SerialPortNumber : " << serialPortNumber << std::endl;
	return serialPortNumber;
}

QString Watchdog::get_expected_version () const {
	if (notification_server_expected_version != "") {
		return notification_server_expected_version;
	}
	else if (update_server_expected_version != "") {
		return update_server_expected_version;
	} 
	else {
		return usb_updater_expected_version;
	}
}

bool Watchdog::update_from_usb () const {
	return usb_updater_expected_version != "" && notification_server_expected_version == "" && update_server_expected_version == "";
} 

Updater::ExpectedVersionStatus Watchdog::on_expected_version () const {
	return Updater::on_expected_version (
		get_expected_version (),
		actual_version,
		config.enable_auto_updates,
		alertwatch_monotonic_time (),
		config.update_poll_interval,
		last_heartbeat_reply_time,
		update_from_usb () // to overcome the 30s restriction for usb updater
	);
}

void Watchdog::timer_timeout () {
	ZoneScoped;
	if (config.show_polling_debug) {
		cerr << "timer_timeout" << endl;
	}

	hang_checkpoint("GKUSBERQ");

	const auto utc_now = QDateTime::currentDateTimeUtc();
	
	send_hw_watchdog_command(HW_Watchdog::CommandType::PET);
	send_hw_watchdog_command(HW_Watchdog::CommandType::UPTIME);

	// check if USB updater get mounted, if yes, get the expected_version
	usb_updater_watchdog();

	refresh();

	// This will update last_status
	get_status(last_status, utc_now);

	if (!config.be_kiosk) {
		start_heartbeat_poll();
	}

	// FELNIQQP Disabled until we need to deploy this.
	// It'll still load the key from disk, but if it doesn't tick then it'll
	// just kinda do nothing

	if (false) {
		api_key_manager.tick(config, alertwatch_monotonic_time());
	}

	auto delta_line = delta_logger.state_to_line(last_status, utc_now);
	delta_logger.inner.line(io_thread, delta_line.line);

	if (dynamic_settings_expiration.decide(alertwatch_monotonic_time(), config.dynamic_settings_expiring_time) == EExpiringFileResult::DeleteFile)
	{
		if (QFile::remove(dynamic_settings_expiration.filename()))
		{
				qDebug() << "Deleted editable dynamic settings XML";
		}
	}

	hang_checkpoint("SG4FBPQX");

	// Check on PTTH. It's kind of like VirtuAlert, but always on
	const bool ptth_should_be_on =
		config.enable_ptth &&
		on_expected_version() != Updater::ExpectedVersionStatus::NeedToUpdate;
	const bool ptth_is_on = ptth_process.state() != QProcess::NotRunning;
	last_status.set(EStatusField::PtthIsOn, ptth_is_on);

	if (!ptth_should_be_on && ptth_is_on)
	{
		// Send SIGKILL instead of SIGTERM - Nothing really bad can happen,
		// and it's more important to not make AlertWatch wait on PTTH.

		ptth_process.kill();
	}
	else if (ptth_should_be_on && !ptth_is_on)
	{
		// logger.write_line ("Starting PTTH");

		metrics.ptth_launch_count += 1;
		ptth_process.start(config.ptth_exe, QStringList{
												"ptth_server",
												"--config-path",
												"ptth_server_local.toml",
												"--asset-root",
												"installed-version/ptth",
												"--name",
												config.serial_number,
												"--relay-url",
												"https://vstalert-update.com/ptth-endpoint",
												"--auto-gen-key",
											});
		ptth_process.closeReadChannel(QProcess::StandardError);
		ptth_process.closeReadChannel(QProcess::StandardOutput);
	}

	tick_dropbear();

	hang_checkpoint("THVPGORL");
}

QString Watchdog::get_actual_alert_version_name () {
	const QFile version_symlink ("installed-version");
	if (version_symlink.exists ()) {
		const auto target = version_symlink.symLinkTarget ();
		const QDir version_dir (target);
		const auto version_name = version_dir.dirName ();
		
		return version_name;
	}
	else {
		return QString ();
	}
}

bool Watchdog::update_should_be_cancelled () const {
	if (updater_process.state () == QProcess::NotRunning) {
		return false;
	}
	else {
		if (get_expected_version () == updating_version) {
			return false;
		}
		else {
			return true;
		}
	}
}

void Watchdog::updater_debug (const char * s) const {
	if (! config.show_updater_debug) {
		return;
	}
	
	cerr << s << endl;
}

void Watchdog::updater_debug (Updater::ExpectedVersionStatus s) const
{
	using Updater::ExpectedVersionStatus;
	
	if (! config.show_updater_debug) {
		return;
	}
	
	switch (s) {
		case ExpectedVersionStatus::NeedToUpdate:
			qDebug() << "Need to update";
			break;
		case ExpectedVersionStatus::UpdatesDisabled:
			qDebug() << "Updates disabled";
			break;
		case ExpectedVersionStatus::NoUpdateCommands:
			qDebug() << "No update commands received";
			break;
		case ExpectedVersionStatus::WaitingForNotificationsServer:
			qDebug() << "Won't update until 30 seconds after launch or notifications server replies";
			break;
		case ExpectedVersionStatus::AlreadyOnExpectedVersion:
			qDebug() << "Already on expected version";
			break;
		case ExpectedVersionStatus::WrongPlatform:
			qDebug() << "M3HLV6VP Expected version is for another platform";
			break;
	}
}

Updater::EAutoUpdaterAction Watchdog::auto_updater_decision_tree (const QString & expected_version, int64_t current_time) const 
{
	using Updater::EAutoUpdaterAction;
	using Updater::ExpectedVersionStatus;
	
	if (! config.enable_auto_updates) {
		updater_debug ("Can't update, enable_auto_updates is false");
		return EAutoUpdaterAction::DoNothing;
	}
	
	const auto oev = on_expected_version ();
	/*
	StateMachineCallbacks cb;
	cb.opaque = (void *)this;
	cb.is_alert_running = [] (const void * opaque) {
		const Watchdog * that = (const Watchdog *)opaque;
		return that->alert_process.state () != QProcess::NotRunning;
	};
	
	state_machine.closure_test (cb);
	*/
	/*
	if (alert_process.state () != QProcess::NotRunning) {
		if (oev != ExpectedVersionStatus::NeedToUpdate) {
			updater_debug (oev);
		}
		else {
			updater_debug ("Can't update, waiting for Alert to stop");
		}
		return EAutoUpdaterAction::DoNothing;
	}
	*/
	
	const bool updater_running = updater_process.state () != QProcess::NotRunning;
	
	if (expected_version == "") {
		if (updater_running) {
			updater_debug ("Cancelling update, expected version is blank");
		}
		else {
			updater_debug ("Won't update, expected version is blank");
		}
		return EAutoUpdaterAction::StopUpdater;
	}
	
	if (update_should_be_cancelled ()) {
		updater_debug ("Cancelling update, expected version changed");
		return EAutoUpdaterAction::StopUpdater;
	}
	
	if (oev != ExpectedVersionStatus::NeedToUpdate) {
		updater_debug (oev);
		return EAutoUpdaterAction::DoNothing;
	}
	
	if (QFile::exists ("versions/" + expected_version)) {
		if (updater_running) {
			updater_debug ("Can't flip versions, updater is still running");
			return EAutoUpdaterAction::DoNothing;
		}
		
		// https://wiki.vst.best/en/tech/technical-requirement-docs/sprint-046/suspend-updates-during-calls
		if (decision_input.server_video_command) {
			updater_debug ("RPXLUMHA Can't flip versions, video call is on");
			return EAutoUpdaterAction::DoNothing;
		}
		if (chromium.subprocess_is_running ()) {
			updater_debug ("H74RYGNE Can't flip versions, video call just ended");
			return EAutoUpdaterAction::DoNothing;
		}
		
		updater_debug ("Flipping to expected version");
		return EAutoUpdaterAction::FlipVersions;
	}
	
	// Both branches of the above 'if' will return early, so pretend
	// there's an 'else' here
	
	const bool updater_never_launched = updater_launch_time == -1;
	const bool update_relaunch_period_expired = updater_never_launched || ((current_time - updater_launch_time) >= config.updater_relaunch_period);
	const bool expected_version_same = expected_version == updating_version;
	const bool prevent_launch = ! update_relaunch_period_expired && expected_version_same;
	
	if (prevent_launch) {
		if (updater_running) {
			updater_debug ("Updater is running");
		}
		else {
			updater_debug ("Can't launch updater, relaunch period hasn't expired");
		}
		return EAutoUpdaterAction::DoNothing;
	}
	
	if (! updater_running) {
		updater_debug ("Starting updater");
		logger.write_line ("Starting updater");
		return EAutoUpdaterAction::StartUpdater;
	}
	
	// Updater is running because the above 'if' returns early
	
	const bool updater_timeout_expired = current_time - updater_launch_time >= config.updater_timeout;
	
	if (! updater_timeout_expired) {
		updater_debug ("Updater is running");
		return EAutoUpdaterAction::DoNothing;
	}
	
	updater_debug ("Updater timed out, stopping updater");
	return EAutoUpdaterAction::StopUpdater;
}

void Watchdog::start_updater (const QString & expected_version, int64_t current_time) {
	updater_process.setWorkingDirectory (".");
	
	QString tarball_name ("VirtuAlert-" + expected_version + ".tar.gz");
	if (config.be_kiosk) {
		tarball_name = "AlertWatchKiosk-" + expected_version + ".tar.gz";
	}

	const QStringList http_args = {
		"updater_2",
		config.updater_repo,
		expected_version,
		config.updater_creds,
		config.keyring_filename,
		config.updater_throttle,
		tarball_name,
	};
	const QStringList usb_args = {
		"updater_usb",
		usb_monitor.get_usb_updater_repo(),
		expected_version,
		config.keyring_filename,
		tarball_name,
	};
	const QStringList args = update_from_usb() ? usb_args : http_args;
	
	if (config.show_updater_debug) {
		updater_process.setProcessChannelMode (QProcess::ForwardedChannels);
		qDebug () << args;
	}
	
	metrics.updater_launch_count += 1;
	updater_process.start ("installed-version/AlertWatch/AlertWatch", args);
	
	updater_run_count += 1;
	usb_monitor.log("updater_run_count: " + to_string(updater_run_count));
	if (updater_run_count >= 2 && update_from_usb()) {
		usb_updater_expected_version = ""; // make the usb_updater_expected_version empty to stop the updater
		usb_monitor.version_update_status = USBUpdaterStatus::Failed;
		usb_monitor.log("updater_run_count exceed limit, version update failed");
	}
	
	if (! config.show_updater_debug) {
		updater_process.closeReadChannel (QProcess::StandardError);
		updater_process.closeReadChannel (QProcess::StandardOutput);
	}
	
	updater_launch_time = current_time;
	updating_version = expected_version;
}

void Watchdog::handle_auto_updates () {
	using Updater::EAutoUpdaterAction;
	
	{
		// For debugging
		if (QFile::remove ("/run/virtualert/alertwatch-bogus-update-KOBEXFDR.txt")) {
			flip_and_relaunch (actual_version);
		}
	}
	
	const auto expected_version = get_expected_version ();
	const auto current_time = alertwatch_monotonic_time ();
	
	switch (auto_updater_decision_tree (expected_version, current_time)) {
		case EAutoUpdaterAction::DoNothing:
			break;
		case EAutoUpdaterAction::StartUpdater:
			if (update_from_usb()) {
				usb_monitor.log("2DDKHDIR start Alert version update");
			}
			start_updater (expected_version, current_time);
			break;
		case EAutoUpdaterAction::StopUpdater:
			updater_process.terminate ();
			updater_process.waitForFinished (2000);
			updater_process.kill ();
			// Reset the relaunch period
			updater_launch_time = -1;
			updater_run_count = 0;
			break;
		case EAutoUpdaterAction::FlipVersions:
			flip_and_relaunch (expected_version);
			break;
	}
	
	const auto updater_hb = readFileToStdString ("/run/virtualert/updater-GM577H5N.msgpack");
	
	try {
		const auto j = json::from_msgpack (updater_hb);

		const string status = static_cast<std::string> (j["status"]);
		const int64_t bytes_per_second = j ["bytes_per_second"];
		const int64_t bytes_downloaded = j ["bytes_downloaded"];
		
		last_status.set (EStatusField::UpdaterStatus, status);
		last_status.set (EStatusField::UpdaterBytesPerSecond, bytes_per_second);
		last_status.set (EStatusField::UpdaterBytesDownloaded, bytes_downloaded);
	}
	catch (const nlohmann::json::exception &) {
		last_status.set (EStatusField::UpdaterStatus, "bad_heartbeat");
	}
	
	last_status.set (EStatusField::UpdaterRunCount, updater_run_count);
}

/// Arms the relauncher and sets AlertWatch to exit on the next Qt event loop iteration

void Watchdog::exit_alertwatch ()
{
	if (! arm_relauncher ())
	{
		logger.write_line ("IJHSU3DR Couldn't arm relauncher, won't exit AW");
		return;
	}
	
	// Give sub-processes the terminate hint while we join the I/O thread
	alert_process.terminate ();
	chromium_kiosk.terminate ();
	native_kiosk_app.terminate();
	unclutter_process.terminate ();
	restart_nm_process.terminate ();
	
	const bool joined_cleanly = io_thread.join (2000);
	
	stop_alert ();
	chromium_kiosk.kill ();
	native_kiosk_app.kill();
	unclutter_process.kill ();
	restart_nm_process.kill ();
	
	if (joined_cleanly) {
		TracyMessageL ("I/O thread joined, exiting process");
		QCoreApplication::exit ();
	}
	else {
		static const auto msg = "Couldn't join I/O cleanly, panicking";
		// Since we're panicking, Tracy won't really work anyway.
		// TracyMessageL (msg);
		throw logic_error (msg);
	}
}

void Watchdog::flip_and_relaunch (const QString & version) {
	if (! arm_relauncher ())
	{
		cerr << "V4KQ5KS6 Couldn't arm relauncher, staying on old version" << endl;
		return;
	}

	send_hw_watchdog_command(HW_Watchdog::CommandType::DISARM);

	const auto rc = QProcess::execute ("installed-version/AlertWatch/flip-symlink-2.bash", QStringList { "versions/" + version });
	if (rc != 0)
	{
		updater_debug ("Couldn't run flip, staying on old version");
		usb_monitor.version_update_status = USBUpdaterStatus::Failed;
		usb_monitor.log("B6HDIDUZ Version update failed. Couldn't run flip, staying on old version");
		return;
	}
	
	ZoneScoped;
	exiting = true;
	logger.write_line_q ("46BNLH3S Exiting for self-update to " + version);
	write_ontime ();
	PersistentMetrics::count_stop_reason (PersistentMetrics::StopReason::SelfUpdate);
	cerr << "46BNLH3S Exiting for self-update" << endl;

	// Record the current update source (Server or USB) and config settings update status (Succeed, Failed, Ignored)
	// Note: Version update successfulness will be determined after relaunch. (Shouldn't reach to this point if version update fails in current run)
	{
		LastRun current_run;
		current_run.updated_from_usb = update_from_usb ();
		current_run.settings_update_status = usb_monitor.updater_status_to_string(usb_monitor.settings_update_status);
		current_run.write ();
	}
	
	exit_alertwatch ();
}

void Watchdog::handle_heartbeat_reply (const string & reply_str) {
	ZoneScoped;
	const HeartbeatReply hbr (reply_str);
	if (! hbr.valid) {
		qDebug () << "Failed to parse cloud reply JSON";
		qDebug () << QString::fromStdString (reply_str);
		return;
	}
	
	if (config.show_polling_debug) {
		qDebug() << "Got poll reply";
	}
	
	dynamic_settings.Risk = hbr.risk;
	if (const auto new_violent_type = hbr.Violent_Type) {
		// C++'s std::optional is kinda useless compared to
		// Rust's Option <> and match. Or Haskell's. Or
		// any other lang that was built around it.
		dynamic_settings.ViolentType = *new_violent_type;
		//qDebug() << "Got violent_type";
	}
	else {
		//qDebug() << "Didn't get violent_type";
	}
	
	dynamic_settings.Volume = hbr.Volume;
	dynamic_settings.Language = hbr.Language;
	dynamic_settings.Opaque = hbr.Opaque;
	dynamic_settings.RoomNo = hbr.room_no;

	// Update the Chromium subprocess' URL
	
	const QString server_video_conf_url = hbr.Video_Conference_Url;
	
	const bool last_video_command = decision_input.server_video_command;
	decision_input.server_video_command = ! hbr.Video_Conference_Url.isEmpty ();
	server_video_url = server_video_conf_url.toUtf8 ().toStdString ();
	
	if (! last_video_command && decision_input.server_video_command) {
		camera_logger.line (io_thread, "Y5NRI3C3 Server to AW: Start video call");
		decision_input.sensor_is_ready = handle_sensor_ready_event (
			config.get_sensor_reset_caution (), 
			decision_input.sensor_is_ready,
			SensorReadyEvent::VideoCallStarting
		);
		VirtuSense::Microphone::Settings s;
		error_codes.microphone = VirtuSense::Microphone::setup (io_thread, microphone_logger, s);
		error_codes.speaker = VirtuSense::Speaker::setup (io_thread, speaker_logger);
	}
	else if (last_video_command && ! decision_input.server_video_command) {
		// Video call ending
		camera_logger.line (io_thread, "VTFBBIVH Server to AW: Stop video call");
	}
	
	decision_input.running_chromium = chromium.subprocess_is_running ();

	dynamic_settings.enable_monitoring = hbr.server_wants_alert_on;

	// Try not to change dynamic_settings after this call - It won't
	// go into the file until the next heartbeat cycle, which causes a 2+
	// second lag

	update_dynamic_settings ();

	on_off_changed.store(hbr.server_wants_alert_on != server_wants_alert_on);
	if (on_off_changed) {
		server_wants_alert_on = hbr.server_wants_alert_on;
		
		qDebug() << "on/off changed:" << server_wants_alert_on;
		
		if (hbr.server_wants_alert_on) {
			if (last_heartbeat_reply_time != -1) {
				patient_admitted_delta = true;
			}
			
			logger.write_line ("Server command changed to 'on'");
			camera_logger.line (io_thread, "DLL5X7MK Server to AW: Start VA");
		}
		else {
			logger.write_line ("Server command changed to 'off'");
			camera_logger.line (io_thread, "VZFDV2LJ Server to AW: Stop VA");
		}
	}
	
	if (const auto expected_version = hbr.Expected_Alert_Version) {
		notification_server_expected_version = *expected_version;
	}
	else {
		notification_server_expected_version = "";
	}
	
	if (const auto dr = hbr.DisableRemote) {
		disable_remote = *dr;
	}
	else {
		// Keep using the last value if none was sent
	}

	const auto now = alertwatch_monotonic_time ();
	last_heartbeat_reply_time = now;
}

void Watchdog::reset_notification_light (bool alert_should_be_on, bool alert_is_on)
{
	// the cleanup function is meant to do its job only when the alert is off
	if (alert_is_on) {
		return;
	}
	// setup to run VirtuAlertOrbbec as a subprocess to control the notification light
	if (reset_light_process.state() == QProcess::Running) {
		reset_light_process.terminate();
		reset_light_process.waitForFinished(2000); // wait a bit for the existing run to finish, otherwise it will continue running unaffected even after starting a new one
	}
	QString cwd = "/home/vst/VirtuSense/VirtuAlert";
	reset_light_process.setWorkingDirectory (cwd);
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
	QString binaryPath = "/installed-version/Alert/VirtuAlertOrbbec";
	env.insert ("LD_LIBRARY_PATH", Platform::vst_alert_ld_library_path ());

	QStringList args = {"--run-notification-light-reset-subprocess"}; 
	if (alert_should_be_on)
	{
		args.push_back ("--server-wants-alert-on");
	}
	logger.write_line ("Resetting the notification light");
	reset_light_process.setProcessEnvironment (env);
	reset_light_process.setProcessChannelMode (QProcess::ForwardedChannels);
	reset_light_process.start (cwd + binaryPath, args);
}

void Watchdog::alert_process_finished (int, QProcess::ExitStatus) {
	ZoneScoped;
	decision_input.sensor_is_ready = handle_sensor_ready_event (
		config.get_sensor_reset_caution (),
		decision_input.sensor_is_ready,
		SensorReadyEvent::VirtuAlertFinished
	);
	
	if (config.show_decision_debug) {
		cerr << "SensorReadyEvent::VirtuAlertFinished" << endl;
	}
	
	if (alert_should_be_on () && alert_process.state () == QProcess::NotRunning) {
		TracyMessageL ("Sensor needs reset because VirtuAlert crashed");
		
		logger.write_line ("Alert process finished but server wants Alert on");
		
		update_astra_bad ();
	}
	
	reset_notification_light (server_wants_alert_on, alert_process.state () != QProcess::NotRunning);
}

void set_xml_tag (QDomDocument & doc, const QString & tagName, const QString & value) {
	const auto node_list = doc.elementsByTagName (tagName);
	if (node_list.isEmpty ()) {
		qDebug() << "Can't find DynamicSettings node";
		return;
	}
	
	auto node_risk_level = node_list.at (0);
	node_risk_level.firstChild ().setNodeValue (value);
}

void rename (const QString & src, const QString & dest) {
	rename (src.toUtf8 ().data (), dest.toUtf8 ().data ());
}

void Watchdog::update_dynamic_settings () {
	const QString destFilename (config.dynamic_settings_filename);
	const QString tempFilename = destFilename + "." + instance_id;
	
	// Write into the temp file (Nobody reads this, only AlertWatch writes it)
	
	{
		QFile runDynamicSettingsFile (tempFilename);
		runDynamicSettingsFile.open (QFile::WriteOnly);
		
		const auto doc_str = dynamic_settings.to_string ();
		
		if (config.show_dynamic_settings) {
			qDebug () << doc_str;
		}
		runDynamicSettingsFile.write (doc_str.toUtf8 ());
	}
	
	// Copy the cloud layer into its temp file
	
	const QString tempConfigFilename = config.dynamic_settings_config_filename + "." + instance_id;
	QFile::copy ("dynamicSettings-config.xml", tempConfigFilename);
	{
		QFile runDynamicSettingsFile (tempConfigFilename);
		runDynamicSettingsFile.open (QFile::WriteOnly | QFile::Append);
	}
	
	// Rename all temp files into place. 
	// This can skew between the files but not within them.
	
	rename (tempConfigFilename, config.dynamic_settings_config_filename);
	rename (tempFilename, destFilename);
}

void Watchdog::start_alert (int64_t current_time, EAlertLaunchReason reason) 
{
	ZoneScoped;
	stop_alert ();

	if (va_heartbeat_state.get_launch_time () && (current_time - *va_heartbeat_state.get_launch_time () < config.vst_alert_relaunch_period)) {
		qDebug() << "Waiting for vst_alert_relaunch_period";
		return;
	}
	
	// At this point we will definitely start VirtuAlert.
	
	// Read any output from before a previous crash
	
	if (! config.show_alert_debug) {
		const auto alert_output = alert_process.readAll ();
		
		if (alert_output.size () >= 1) {
			virtu_alert_output_buffers.push_back (alert_output);
			while (virtu_alert_output_buffers.size () > 30) {
				virtu_alert_output_buffers.pop_front ();
			}
		}
		
		if (virtu_alert_output_buffers.size () >= 1) {
			const auto utc_now = QDateTime::currentDateTime ();
			const auto current_month_dir = config.sdcard_data_path + "/va_output/" + utc_now.toString ("yyyy_MM");
			
			QDir ().mkpath (current_month_dir);
			
			const auto now_string = utc_now.toString ("yyyy_MM_dd_HH_mm_ss") + ".txt";
			
			QFile f (current_month_dir + "/" + now_string);
			f.open (QFile::WriteOnly | QFile::Append);
			
			for (const auto & output_block: virtu_alert_output_buffers) {
				f.write (output_block);
			}
			
			virtu_alert_output_buffers.clear ();
		}
	}
	
	// Copy the versioned dynamicSettings file to /run
	{
		const QString versioned_fn ("/run/virtualert/dynamicSettings.xml");
		const auto temp_fn = versioned_fn + "." + instance_id;
		QFile::copy (config.dynamic_settings_source, temp_fn);
		rename (temp_fn.toUtf8 ().data (), versioned_fn.toUtf8 ().data ());
	};
	
	update_dynamic_settings ();
	// Delete the heartbeat file so we won't send a stale one from a previous run
	QFile::remove (config.heartbeat_filename);
	
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
	QString alert_depends = Platform::vst_alert_ld_library_path ();
	if (detected_cameras.femto_bolt || detected_cameras.femto_mega) {
		alert_depends += ":installed-version/Alert/alert_dependencies/OrbbecK4a";
	}
	env.insert ("LD_LIBRARY_PATH", alert_depends);
	env.insert ("DISPLAY", config.vst_alert_display);

	
	// Qt docs say this only takes effect when the process starts
	// We can manage the forwarding manually but it's more work
	
	if (config.show_alert_debug) {
		alert_process.setProcessChannelMode (QProcess::ForwardedChannels);
	}
	else {
		// If we aren't forwarding the channels, merge them so we can write them
		// to a log file easily
		
		alert_process.setProcessChannelMode (QProcess::MergedChannels);
	}
	
	alert_process.setProcessEnvironment (env);
	
	QStringList args;
	
	switch (reason) {
		case EAlertLaunchReason::AlertCrashed:
			logger.write_line ("VirtuAlertRestart (AlertCrashed)");
			persistent_metrics = PersistentMetrics::count_event (PersistentMetrics::Event::VirtuAlertRestart);
			args.push_back ("--launch-after-crash");
			qDebug() << "Launching Alert because AlertCrashed";
			break;
		case EAlertLaunchReason::PatientAdmitted:
			logger.write_line ("VirtuAlertRestart (PatientAdmitted)");
			qDebug() << "Launching Alert because PatientAdmitted";
			break;
		case EAlertLaunchReason::PowerCycle:
			logger.write_line ("VirtuAlertRestart (PowerCycle)");
			qDebug() << "Launching Alert because PowerCycle";
			args.push_back ("--launch-after-power-cycle");
			break;
		case EAlertLaunchReason::AlertUpdated:
			logger.write_line ("VirtuAlertRestart (AlertUpdated)");
			qDebug() << "Launching Alert because AlertUpdated";
			args.push_back ("--launch-after-update");
			break;
		case EAlertLaunchReason::AlertWatchRestarted:
			logger.write_line ("VirtuAlertRestart (AlertWatchRestarted)");
			qDebug() << "Launching Alert because AlertWatchRestarted";
			args.push_back ("--launch-after-update");
			break;
		case EAlertLaunchReason::ConfigChanged:
			logger.write_line ("VirtuAlertRestart (ConfigChanged)");
			qDebug() << "Launching Alert because ConfigChanged";
			args.push_back ("--launch-after-update");
			break;
		default:
			logger.write_line ("VirtuAlertRestart (Invalid reason)");
			qDebug() << "Launching Alert for an invalid reason";
			break;
	}
	
	if (disable_remote) {
		args.push_back ("--no-remote");
	}
	
	QFile::copy (
		"installed-version/AlertWatch/alsoftrc",
		"/home/ubuntu/.alsoftrc"
	);
	
	// This should be the only place VirtuAlert is ever started
	metrics.va_launch_count += 1;
	
	// qDebug() << "Launching Alert with" << args;
	
	alert_process.start (QFileInfo (config.vst_alert_exe).canonicalFilePath (), args);
	va_heartbeat_state.alert_launched (current_time);
	
	TracyMessageL ("Started VirtuAlert");
	
	logger.write_line ("ZSQRZ3QU Started Alert.");
	
	// Set this just to be safe - Doesn't hurt to make a few redundant calls
	// to disable-numpads, so it's idempotent
	need_to_disable_numpads = true;
}

void Watchdog::stop_alert () {
	ZoneScoped;
	if (alert_process.state() == QProcess::NotRunning) {
		return;
	}
	
	//qDebug () << "Stopping Alert";
	logger.write_line ("Stopping Alert.");
	camera_logger.line (io_thread, "XUM62KXY AW stopping VA");
	alert_process.terminate ();
	alert_process.waitForFinished (config.vst_alert_stop_timeout);
	alert_process.kill ();
	
		// Delete the heartbeat file so we won't send a stale one from a previous run
	QFile::remove (config.heartbeat_filename);
}

void Watchdog::read_alert_heartbeat (int64_t current_time) {
	ZoneScoped;
	QFile f (config.heartbeat_filename);
	if (! f.open (QFile::ReadOnly)) {
		return;
	}
	
	const QByteArray ba = f.readAll ();
	f.close ();
	
	const auto delta = va_heartbeat_state.set_heartbeat (ba, current_time);
	const auto & hb = delta.new_hb;
	const auto & old_hb = delta.old_hb;
	
	if (config.show_liveness_debug) {
		qDebug ()
		<< "Liveness:"
		<< delta.live
		<< hb.frames
		<< hb.client_time
		<< hb.time
		<< hb.type_raw
		;
	}
}

void Watchdog::reboot (
	ERebootReason reason,
	PersistentMetrics::StopReason stop_reason
) {

	exiting = true;
	send_hw_watchdog_command(HW_Watchdog::CommandType::DISARM);
	auto& rebootMgt = Singleton<RebootReasonMgr>::Instance();
	logger.write_line (rebootMgt.get_reason_str(reason));
	write_ontime ();
	rebootMgt.write_reboot_reason(reason);
	PersistentMetrics::count_stop_reason (stop_reason);
	
	//io_thread.join ();
	stop_alert ();
	QProcess p;
	
	if (qgetenv ("VST_66ERBRPF_FAKE_REBOOT") == "1")
	{
		p.start ("sleep", QStringList {"300"});
	}
	else
	{
		p.start ("reboot");
	}
	
	// Try not to exit the process. That would cause the relauncher to start us
	// up while the system is rebooting. Just sleep a bunch.
	
	for (uint32_t i = 0; i < 12; i++) {
		if (p.state () == QProcess::Running)
		{
			logger.write_line ("SYMUXR4X `reboot` running");
		}
		else if (p.exitStatus () == QProcess::NormalExit && p.exitCode () == 0)
		{
			logger.write_line ("JZNA3DZZ `reboot` not running, exited normally");
		}
		else
		{
			logger.write_line ("DIFWGLIT `reboot` not running, exited strangely");
		}
		logger.write_line ("V4772SJY Waiting on reboot...");
		QThread::sleep (10);
	}

	

	
	// https://wiki.vst.best/en/tech/technical-requirement-docs/sprint-052/aw-fix-reboot-hang
	// If the reboot doesn't kick in after 2 minutes, give up and just restart AW,
	// since its internal state might be trashed from the attempted reboot.
	// 
	// NUC shutdown is supposed to take maybe 10 seconds and be back up within 3 minutes.
	// Not multiple hours.
	
	logger.write_line ("4AXP4Z7N Failed to auto-reboot, power cycling NUC...");
	p.kill ();
	PersistentMetrics::count_stop_reason (PersistentMetrics::StopReason::FailedToAutoReboot);
	exiting = false;

	// If we get here, the reboot didn't work. Power cycle with hardware watchdog.
	logger.write_line("4H6BFR3E Hardware watchdog power cycled NUC... ");
	send_hw_watchdog_command(HW_Watchdog::CommandType::DISARM);
	send_hw_watchdog_command(HW_Watchdog::CommandType::PET);

	// the sleep time has to be more than the watchdog timeout	
	QThread::sleep (100);
	
	// Exiting AW as a fallback when HW Watchdog is unavailable
	exit_alertwatch ();
}

enum class ProcessStateDeltaDecision {
	Keep,
	StartNow,
	StopNow,
};

ProcessIntendedState process_feature_flag (ProcessIntendedState x, bool b) {
	if (b) {
		return x;
	}
	else {
		return ProcessIntendedState::stop ();
	}
}

/// Translates from "start idempotent" and "stop idempotent" commands to
/// "start now", "stop now", or "keep".

ProcessStateDeltaDecision process_state_delta (
	const QProcess & proc, 
	ProcessIntendedState pis, 
	bool feature_flag
)
{
	const auto state = proc.state ();
	
	if (feature_flag) {
		if (pis.stop_idem && state != QProcess::NotRunning) {
			return ProcessStateDeltaDecision::StopNow;
		}
		else if (pis.start_idem && state == QProcess::NotRunning) {
			return ProcessStateDeltaDecision::StartNow;
		}
	}
	else {
		if (state != QProcess::NotRunning) {
			return ProcessStateDeltaDecision::StopNow;
		}
	}
	
	return ProcessStateDeltaDecision::Keep;
}

void Watchdog::refresh () {
	if (config.be_kiosk) {
		refresh_as_kiosk ();
	}
	else {
		refresh_as_sensor ();
	}
}

void Watchdog::refresh_as_kiosk () {
	FrameMark;
	ZoneScoped;

    // Process to restart network manager if we can't reach the internet
    {
        // get current time
        const int64_t current_time = alertwatch_monotonic_time();
        if (restart_nm_process.state() == QProcess::NotRunning) {
            // if last restart time is more than 5 minutes ago, check if we can reach internet and if not restart nm
            if (last_nm_restart_time == 0 || last_config_reply_time==-1) {
                last_nm_restart_time = alertwatch_monotonic_time();
            } else if ((alertwatch_monotonic_time() - last_nm_restart_time > 5 * 60 * 1000) && (alertwatch_monotonic_time() - last_config_reply_time > 5 * 60 * 1000)) {
                // use bash commands to check if we can reach internet and restart network manager if no internet
                cerr << "No config reply in last 5 minutes. Checking for internet and if not restarting NetworkManager" << endl;
                const QStringList args = QStringList() << "-c" << "ping -q -c1 example.com >/dev/null || ping -q -c1 google.com >/dev/null || sudo systemctl restart NetworkManager";
                restart_nm_process.start("bash", args);
                last_nm_restart_time = alertwatch_monotonic_time();
            }
        }
    }
	
	// De-dupe cookie 6YNFNAXG
	const auto new_local_config_mtime = QFileInfo ("watchdog-config-local.json").lastModified ();
	if (new_local_config_mtime != local_config_mtime) {
		local_config_mtime = new_local_config_mtime;
		qDebug() << "Reloading local config";
		reload_alertwatch_config (config, initial_config, logger);
		tick_system_control (); // Refresh timezone, TLS certs, other system stuff
	}
	
	// Do hourly tasks even if the clock is wrong
	
	const auto now = alertwatch_monotonic_time ();
	if (now >= next_hourly_status_ms) {
		const auto option_sys_info = io_thread.get_system_info ();
		if (const auto sys_info = option_sys_info) {
			last_status.update_hourly_system_info (*sys_info);
			io_thread.enqueue_delete_old_logs (config.log_deleter);
		}
		
		PersistentMetrics::set_ntp_epoch_time ();
		write_ontime ();
		
		const auto netstat_line = network_ifaces.get_netstat_json_string ();
		netstat_logger.line (io_thread, netstat_line);
		
		while (now >= next_hourly_status_ms) {
			next_hourly_status_ms += 1000 * config.hourly_interval_s;
		}
	}
	
	start_update_poll ();
	
	{
		// Report to config server if needed
		
		const auto now = alertwatch_monotonic_time ();
		const auto should_start = config_curl.decide (now) == ETimeoutActions::Start;
		
		if (should_start) {
			const auto wifi_info = network_ifaces.get_wifi_info ();
			const auto eth_info = network_ifaces.get_eth_info ();
			
			have_link_local_address = wifi_info.has_link_local || eth_info.has_link_local;
			
			last_status.set (EStatusField::WifiIpAddress, wifi_info.ips);
			last_status.set (EStatusField::WifiMacAddress, wifi_info.mac);
			
			last_status.set (EStatusField::EthernetIpAddress, eth_info.ips);
			last_status.set (EStatusField::EthernetMacAddress, eth_info.mac);
			
			decision_input.have_ethernet_ip = ! eth_info.ips.isEmpty ();
			
			start_config_poll (now);
		}
	}
	
	// Maintain sub-processes for kiosk mode
	
	if (config.use_chromium_in_kiosk_mode){
		if (chromium_kiosk.state () == QProcess::NotRunning) {
			QString exe_name ("chromium-browser");
			if (QFile::exists ("/usr/bin/chromium")) {
				exe_name = "/usr/bin/chromium";
			}
			else if (QFile::exists ("/usr/bin/google-chrome")) {
				exe_name = "/usr/bin/google-chrome";
			}
			
			QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
			env.insert ("DISPLAY", ":0");
			
			chromium_kiosk.setProcessEnvironment (env);
			
			const QStringList args {
				"https://console.vst-one.com",
				"--password-store=basic",
				"--user-data-dir=VST_SD/chromium-kiosk",
				"--simulate-outdated-no-au='Tue, 31 Dec 2099 23:59:59 GMT'",
				"--kiosk",
			};
			chromium_kiosk.start (exe_name, args);
			chromium_kiosk.closeReadChannel (QProcess::StandardOutput);
			chromium_kiosk.closeReadChannel (QProcess::StandardError);
		}
		
		if (unclutter_process.state () == QProcess::NotRunning) {
			unclutter_process.start ("unclutter");
			unclutter_process.closeReadChannel (QProcess::StandardOutput);
			unclutter_process.closeReadChannel (QProcess::StandardError);
		}
	}

    if (config.run_native_kiosk_app) {
        if (native_kiosk_app.state() == QProcess::NotRunning){
            QString exe_name ("/usr/bin/bash");
            const QStringList args {
                "installed-version/AlertWatch/launch-native-kiosk.bash"
            };
            native_kiosk_app.start(exe_name, args);
            native_kiosk_app.closeReadChannel(QProcess::StandardOutput);
            native_kiosk_app.closeReadChannel(QProcess::StandardError);
        }
    }
	
	refresh_remote_reboot (now);
	refresh_hostname ();
}

void Watchdog::refresh_as_sensor () {
	FrameMark;
	
	ZoneScoped;

	if(stop_alert_flag.exchange(false)) {
		stop_alert();
	}
	
	decision_input.server_command = alert_should_be_on ();

	// This part solves the issue that when switching from with-internet to no-internet environment,
	// updates from usb-updater does not work because unrefreshed decision "flags" make the system thinks that it still has internnet.
	{
		// Check the connection to servers
		const bool servers_connected = AutoReboot::server_connected (
			alertwatch_monotonic_time(), 
			last_heartbeat_reply_time, 
			last_config_reply_time, 
			config.auto_reboot_timeout_s
		);
		// Reset the "flags" used in version update and settings update
		if (! servers_connected) {
			notification_server_expected_version = ""; // comment this out when testing with mock-update-server, as we have to fake the server is connected
			update_server_expected_version = "";
			cloud_config.connected_to_acs = false;
		}
	}

	// De-dupe cookie 6YNFNAXG
	const auto new_local_config_mtime = QFileInfo ("watchdog-config-local.json").lastModified ();
	if (new_local_config_mtime != local_config_mtime) {
		local_config_mtime = new_local_config_mtime;
		qDebug() << "Reloading local config";
		reload_alertwatch_config (config, initial_config, logger); // cloud layer still has priority
		tick_system_control (); // Refresh timezone, TLS certs, other system stuff
	}
	
	if (config.enable_auto_reboot) {
		const auto now = alertwatch_monotonic_time ();

		// Prioritised the reboot by:
		// 1, sd_read_only_fix
		// 2. wan_unreachable
		// 3. reboot or power cycle from ACS
		// 4. sensor_reset_consecutive_failures
		// 5. notification_light_fix

		const auto decision_wan_unreachable = AutoReboot::should_reboot (
			now, 
			last_heartbeat_reply_time, 
			last_config_reply_time, 
			config.auto_reboot_timeout_s,
			updater_process.state () != QProcess::NotRunning
		);

		if (
			(config.enable_sd_read_only_fix && ! io_thread.metrics().last_write_succeeded) ||
			(now > 5 * 60 * 1000 && 
			instance_id == config.system_reboot_sd_read_only && 
			! config.system_reboot_sd_read_only.isEmpty ())
		) {
			const auto root_blue_read_only = check_mount_point_read_only("/dev/mapper/ubuntu--vg-root--blue / ext4 ro,relatime");
			// check if ubuntu--vg-root--blue is mount as read-only
			if (root_blue_read_only.has_value() && root_blue_read_only.value()) {
				run_fsck("/dev/mapper/ubuntu--vg-root--blue");
				set_reboot_reason_and_stop(ERebootReason::SD_Read_Only, PersistentMetrics::StopReason::SDReadOnly);
				start_healthcheck_poll_with_reboot();
				return;
			}
			// check if ubuntu--vg-data is mount as read-only
			else {
				const auto data_read_only = check_mount_point_read_only("/dev/mapper/ubuntu--vg-data /data ext4 ro,relatime");
				if (data_read_only.has_value() && data_read_only.value()) {
					set_reboot_reason_and_stop(ERebootReason::SD_Read_Only, PersistentMetrics::StopReason::SDReadOnly);
					start_healthcheck_poll_with_reboot();
					return;
				}
			}
			// if both partitions are not ro, do nothing
		}
		
	
	const auto utc_now = QDateTime::currentDateTimeUtc();
	const auto now_timestamp = utc_now.toMSecsSinceEpoch();
	const auto now_string = utc_now.toString("yyyy_MM_dd_HH_mm_ss");

	// Initialize the file path locally.
	const std::string powerCycleFilePath = "/data/VirtuSense/VirtuAlert/powercycle.json";

	if (decision_wan_unreachable == AutoReboot::Decision::PowerCycle) {
		if (Watchdog::canAttemptPowerCycle(now_timestamp, powerCycleFilePath)) {
			// Log the attempt before calling power_cycle.
			Watchdog::updateRebootTypeLog(true, now_timestamp, now_string.toStdString(), powerCycleFilePath);
			
			// Attempt the power cycle.
			power_cycle();
			
			if (!lastPowerCycleSuccessful) {
				Watchdog::updateRebootTypeLog(false, now_timestamp, now_string.toStdString(), powerCycleFilePath);
				reboot(ERebootReason::Network_Loss, PersistentMetrics::StopReason::AutoRebootLostNetwork);
			}
		} else {
			reboot(ERebootReason::Network_Loss, PersistentMetrics::StopReason::AutoRebootLostNetwork);
		}
	}

		
		if (decision_wan_unreachable == AutoReboot::Decision::Reboot) {
			if (config.enable_reboot_suppression && have_link_local_address) {
				if (link_local_suppressed_reboots == 0) {
					logger.write_line ("Link-local suppressed a reboot (first-time)");
				}
				link_local_suppressed_reboots += 1;
			}
			else if (config.enable_reboot_suppression && last_curl_code == "cancelled") {
				if (curl_code_suppressed_reboots == 0) {
					logger.write_line ("Curl code suppressed a reboot (first-time)");
				}
				curl_code_suppressed_reboots += 1;
			}
			else {
				reboot (ERebootReason::Network_Loss, PersistentMetrics::StopReason::AutoRebootLostNetwork);
				return;
			}
		}

		if (config.power_cycle_from_ACS == instance_id && !config.power_cycle_from_ACS.isEmpty ()) {
			power_cycle();
			return;
		}

		if (
			now > 5 * 60 * 1000 && 
			instance_id == config.system_reboot && 
			! config.system_reboot.isEmpty ()
		) {
			set_reboot_reason_and_stop(ERebootReason::Remote_Request, PersistentMetrics::StopReason::RemoteReboot);
			start_healthcheck_poll_with_reboot();
			return;
		}

		if (now > 5 * 60 * 1000 && sensor_reset_consecutive_failures >= 10) {
			set_reboot_reason_and_stop(ERebootReason::Sensor_Loss, PersistentMetrics::StopReason::AutoRebootLostSensor);
			start_healthcheck_poll_with_reboot();
			return;
		}

		if (config.enable_reboot_fix_notification_light && server_wants_alert_on)
		{
			// If the notification light is on, turn it off
			const auto new_hb = va_heartbeat_state.get_parsed_heartbeats();
			if (new_hb.new_hb.call_light_status != "disconnected")
			{
				last_time_light_connected_ts = QDateTime::currentDateTime();
				auto& rebootMgt = Singleton<RebootReasonMgr>::Instance();
				rebootMgt.set_reboot_fix (ERebootReason::Notification_Light, true);
			}

			optional<QDateTime> last_reboot_time = Utils::get_last_reboot_time();
			auto const timestamp_now = QDateTime::currentDateTime();
			const auto elapsed_time_min = last_time_light_connected_ts.secsTo(timestamp_now) / 60.0;
			const bool light_disconnected_for_too_long = elapsed_time_min > config.max_t_light_connection_min;
			if (light_disconnected_for_too_long)
			{
				notif_light_logger.line (io_thread, "Notification-Light has been disconnected for : " + to_string(elapsed_time_min) + " minutes");
				if (last_reboot_time.has_value())
				{
					auto const reboot_time_diff = last_reboot_time.value().secsTo(timestamp_now);
					double reboot_time_diff_hrs = reboot_time_diff / 3600.0;
					const bool rebooted_too_recently = reboot_time_diff_hrs < (double)config.min_t_bw_reboots_hrs;
					int64_t reboot_count = PersistentMetrics::get_key_count_from_db (
											PersistentMetrics::stop_reason_str (PersistentMetrics::StopReason::LightDisconnected)
										);
					const bool reboot_count_valid = (reboot_count != -1);
					if (reboot_time_diff_hrs >= config.max_hrs_to_set_reboots_per_day && reboot_count_valid)
					{
						PersistentMetrics::reset_counter (PersistentMetrics::stop_reason_str (PersistentMetrics::StopReason::LightDisconnected));
						notif_light_logger.line (io_thread, "Resetting Notification-Light reboot count");
					}
					const bool n_reboots_within_limit = (reboot_count < config.max_reboots_per_day_for_light_fix);
					// Decide if reboot required
					if (!rebooted_too_recently && n_reboots_within_limit && reboot_count_valid)
					{
						set_reboot_reason_and_stop(ERebootReason::Notification_Light, PersistentMetrics::StopReason::LightDisconnected);
						start_healthcheck_poll_with_reboot();
						return;
					}
					else if (!n_reboots_within_limit && (reboot_count < config.max_reboots_per_day_for_light_fix + 1))
					{
						notif_light_logger.line (io_thread, "Notification-Light reboot limit exceeded");
					}
				}
			}
		}
	}

	if (config.ntp_servers != last_applied_ntp_servers) {
		last_applied_ntp_servers = config.ntp_servers;
		if (set_ntp_servers(last_applied_ntp_servers.toStdString())) {
			logger.write_line("Set NTP servers: " + last_applied_ntp_servers.toStdString());
			// restart NTP service to apply the config changes
			QProcess ntp_service;
			ntp_service.start("sudo", QStringList{"systemctl", "restart", "systemd-timesyncd"});
			if (! ntp_service.waitForFinished(5000)) {
				logger.write_line("Fails to apply NTP servers config change. Restart NTP service timeout.");
				ntp_service.kill();
			}
		}
	}

	if (! config.show_alert_debug && alert_process.bytesAvailable () > 0) {
		const auto alert_output = alert_process.readAll ();
		
		if (alert_output.size () > 0) {
			virtu_alert_output_buffers.push_back (alert_output);
			while (virtu_alert_output_buffers.size () > 30) {
				virtu_alert_output_buffers.pop_front ();
			}
		}
	}
	
	if (alertwatch_monotonic_time () > 30 * 1000 && configure_remote_process.state () != QProcess::NotRunning) 
	{
		configure_remote_process.kill ();
	}
	
	if (true || need_to_disable_numpads) {
		ZoneScoped;
		// I didn't feel like making a second timer, so every couple seconds
		// disable numpads if we've connected any recently
		if (disable_numpads_process.state () == QProcess::NotRunning) {
			disable_numpads_process.start (config.numpad_connected_hook);
			
			if (! config.show_numpad_debug) {
				disable_numpads_process.closeReadChannel (QProcess::StandardOutput);
				disable_numpads_process.closeReadChannel (QProcess::StandardError);
			}
		}
	}
	
	if (config.enable_auto_wifi) {
		ZoneScoped;
		const auto now = alertwatch_monotonic_time ();
		
		const bool never_got_hb_reply = last_heartbeat_reply_time == -1;
		const bool last_hb_reply_is_old = now - last_heartbeat_reply_time >= config.heartbeat_wifi_trigger_interval;
		if (now >= config.heartbeat_wifi_trigger_interval && (never_got_hb_reply || last_hb_reply_is_old)) {
			if (! try_to_connect_wifi) {
				if (config.wifi.show_wifi_debug) {
					qDebug() << "Haven't gotten a heartbeat reply recently, trying to reconnect WiFi";
				}
				wifi_logger.line (io_thread, "HLOJJBCB Trying to reconnect WiFi");
			}
			try_to_connect_wifi = true;
		}
		
		const auto wifi_config = io_thread.get_wifi_config ();
		
		const auto wifi_decision = wifi_manager.tick (
			Wifi::TickArgs {
				try_to_connect_wifi,
				config.wifi,
				now
			},
			wifi_config
		);
		if (wifi_decision.start_script) {
			wifi_logger.line (io_thread, "KSS5DNNE Started WiFi script");
		}
		else if (wifi_decision.stop_script_timed_out) {
			wifi_logger.line (io_thread, "E5EBDZRY Stopped WiFi script, timeout");
		}
		else if (wifi_decision.stop_script_success) {
			wifi_logger.line (io_thread, "3ECVN2GF Stopped WiFi script, success");
		}
	}
	
	// Do hourly tasks even if the clock is wrong
	
	const auto now = alertwatch_monotonic_time ();
	if (now >= next_hourly_status_ms) {
		const auto option_sys_info = io_thread.get_system_info ();
		if (const auto sys_info = option_sys_info) {
			last_status.update_hourly_system_info (*sys_info);
			io_thread.enqueue_delete_old_logs (config.log_deleter);
		}
		
		PersistentMetrics::set_ntp_epoch_time ();
		write_ontime ();
		
		const auto netstat_line = network_ifaces.get_netstat_json_string ();
		netstat_logger.line (io_thread, netstat_line);

		// log lsusb output every one hour
		const auto lsusb_output = Utils::get_lsusb ();
		if (lsusb_output.has_value ()) {
			lsusb_logger.line(io_thread, lsusb_output.value ().toStdString ());
		}
		
		while (now >= next_hourly_status_ms) {
			next_hourly_status_ms += 1000 * config.hourly_interval_s;
		}
	}
	
	if (date_is_wrong (config)) {
		// Don't start Alert or do any network activity if NTP hasn't activated
		// If the clock is set back before 2019 it will take us an extra timer tick
		// to notice but I don't care because that shouldn't happen.
		if (! try_to_connect_wifi) {
			if (config.wifi.show_wifi_debug) {
				qDebug() << "System date is wrong, trying to connect to WiFi";
			}
			wifi_logger.line (io_thread, "7LYU3H22 Trying to reconnect WiFi");
		}
		try_to_connect_wifi = true;
		//timer.setInterval (config.heartbeat_interval_alert_off);
	}
	else {
		if (! got_minimum_date) {
			// This should happen once per launch, unless the clock gets set back before 2020
			got_minimum_date = true;
			const auto seconds_waited = (alertwatch_monotonic_time ()) / 1000;
			logger.write_line ("Got minimumDate after " + to_string (seconds_waited) + " s");
		}
	}
	
	const qint64 current_time = alertwatch_monotonic_time ();
	
	decision_input.running_virtualert = alert_process.state () != QProcess::NotRunning;
	
	if (decision_input.running_virtualert) {
		read_alert_heartbeat (current_time);
	}
	
	decision_input.running_qr_scanner = qr_process.state () != QProcess::NotRunning;
	decision_input.try_connect_wifi = try_to_connect_wifi;
	if (decision_input.try_connect_wifi) {
		decision_input.wifi_configured = 
		QFile::exists (config.sdcard_config_path + "/wifi.json") ||
		QFile::exists ("wifi-qr.json");
	}
	decision_input.enable_qrs = config.enable_qr_scanner;

	detected_cameras = Utils::detect_cameras();
	
	const auto decision = Decision::decide_3 (decision_input);
	
	{
		stringstream s;
		
		s << "Decision: '" << Decision::to_fixed_code (decision_input) << "' --> '" << Decision::to_fixed_code (decision) << "' ("
		<< Decision::to_desc (decision_input) << " --> " << Decision::to_desc (decision) << ")";
		
		const string decision_debug_line = s.str ();
		
		// TracyMessage (decision_debug_line.c_str (), decision_debug_line.size ());
		
		if (decision_debug_line != last_decision_debug_line && config.show_decision_debug) {
			cout << decision_debug_line << endl;
		}
		last_decision_debug_line = decision_debug_line;
		last_status.set (EStatusField::DecisionDebug, decision_debug_line);
	}
	
	if (decision.start_sensor_reset && ! decision_input.running_sensor_reset) {
		start_sensor_reset ();
	}

	if (on_off_changed.exchange(false)) {
		reset_notification_light(server_wants_alert_on, alert_process.state() != QProcess::NotRunning);
	}
	
	const string old_chromium_url = chromium.get_url ();
	const string new_chromium_url = (decision.run_chromium) ? server_video_url : "";
	
	if (old_chromium_url == "" && new_chromium_url == "") {
		
	}
	else if (old_chromium_url == "" && new_chromium_url != "") {
		camera_logger.line (io_thread, "SA5GP5B5 AW starting Chromium");
	}
	else if (old_chromium_url != "" && new_chromium_url == "") {
		camera_logger.line (io_thread, "L54XMNRP AW stopping Chromium");
	}
	else if (old_chromium_url != new_chromium_url) {
		camera_logger.line (io_thread, "LWNQ6X5U AW changing Chromium URL");
	}

	chromium.set_url (new_chromium_url, current_time);

	const auto vc_log_entry = video_call_debugger.update(new_chromium_url != "");

	if(!vc_log_entry.isEmpty()){
		video_call_logger.line(io_thread, vc_log_entry.toStdString());
	}
	
	// dely end

	if (decision.run_chromium != dynamic_settings.run_video_loopback) {
		dynamic_settings.run_video_loopback = decision.run_chromium;
		
		if (dynamic_settings.run_video_loopback) {
            dynamic_settings.using_websocket = server_video_url.find("notify") != string::npos;
			camera_logger.line (io_thread, "HX3M4TFI AW to VA: Start video loopback");
		}
		else {
			camera_logger.line (io_thread, "BDGN2DUC AW to VA: Stop video loopback");
			alert_resume_time = current_time;
		}
	}
	
	if (decision.run_virtualert && !detected_cameras.no_camera_detected()) {
		//timer.setInterval (config.heartbeat_interval_alert_on);
		
		const bool alert_still_booting = current_time - va_heartbeat_state.get_launch_time ().value_or (-1) < config.vst_alert_start_timeout;
		
		const bool heartbeat_good = current_time - va_heartbeat_state.get_heartbeat_time () < config.vst_alert_heartbeat_timeout;
		
		if (! decision_input.running_virtualert) {
			EAlertLaunchReason reason = EAlertLaunchReason::InvalidReason;
			
			if (patient_admitted_delta) {
				reason = EAlertLaunchReason::PatientAdmitted;
			}
			else if (config_change_delta) {
				reason = EAlertLaunchReason::ConfigChanged;
			}
			else if (va_heartbeat_state.get_launch_time ()) {
				reason = EAlertLaunchReason::AlertCrashed;
			}
			else if (! last_run.existed) {
				reason = EAlertLaunchReason::PowerCycle;
			}
			else if (last_run.version != actual_version.toUtf8 ().toStdString ()) {
				reason = EAlertLaunchReason::AlertUpdated;
			}
			else if (last_run.instance_id != instance_id.toUtf8 ().toStdString ()) {
				reason = EAlertLaunchReason::AlertWatchRestarted;
			}
			
			camera_logger.line (io_thread, "B4OGUX2E AW starting VA");
			
			start_alert (current_time, reason);
		}
		else if (heartbeat_good) {
			// If the heartbeat is good and we launched Alert,
			// everything's fine
			
			patient_admitted_delta = false;
			config_change_delta = false;
		}
		else if (alert_still_booting) {
			qDebug () << "grace period while Alert boots";
		}
		else if (alert_resume_time && (current_time - *alert_resume_time <= 4000)) {
			camera_logger.line (io_thread, "IXYDTWSD AW in grace period while VA resumes");
		}
		else {
			update_display ();
			cerr << "MD2IB4JD Alert not responding, heartbeat timed out" << endl;
			logger.write_line ("MD2IB4JD Alert not responding, heartbeat timed out.");
			camera_logger.line (io_thread, "AKZBMCWX AW starting VA (AlertCrashed)");
			stop_alert ();
		}
	}
	else {
		//timer.setInterval (config.heartbeat_interval_alert_off);
		update_display ();
		stop_alert ();
	}
 
	start_update_poll ();
	// This will update the slow-changing status fields
	const auto alert_pid = alert_process.processId ();
	io_thread.set_virtualert_pid (alert_pid);
	
	{
		// Report to config server if needed
		
		const auto now = alertwatch_monotonic_time ();
		const auto should_start = config_curl.decide (now) == ETimeoutActions::Start;
		
		if (should_start) {
			const auto wifi_info = network_ifaces.get_wifi_info ();
			const auto eth_info = network_ifaces.get_eth_info ();
			
			have_link_local_address = wifi_info.has_link_local || eth_info.has_link_local;
			
			last_status.set (EStatusField::WifiIpAddress, wifi_info.ips);
			last_status.set (EStatusField::WifiMacAddress, wifi_info.mac);
			
			last_status.set (EStatusField::EthernetIpAddress, eth_info.ips);
			last_status.set (EStatusField::EthernetMacAddress, eth_info.mac);
			
			decision_input.have_ethernet_ip = ! eth_info.ips.isEmpty ();
			
			start_config_poll (now);
		}
	}
	
	switch (process_state_delta (qr_process, decision.qr_scanner, config.enable_qr_scanner)) {
		case ProcessStateDeltaDecision::StartNow: {
			cerr << "Starting QR scanner" << endl;
			QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
			QString alert_depends = Platform::vst_alert_ld_library_path ();
			if (detected_cameras.femto_bolt || detected_cameras.femto_mega) {
				alert_depends += ":installed-version/Alert/alert_dependencies/OrbbecK4a";
			}
			env.insert ("LD_LIBRARY_PATH",alert_depends);
			env.insert ("DISPLAY", config.vst_alert_display);
			qr_process.setProcessEnvironment (env);
			qr_process.start ("installed-version/Alert/VirtuAlertOrbbec", QStringList {
				"--run-qr-scanner",
			});
		}break;
		case ProcessStateDeltaDecision::StopNow:
			cerr << "Stopping QR scanner" << endl;
			qr_process.terminate ();
			break;
		default:
			break;
	}
	
	// Install system agent if requested by feature flag
	if (
		config.backfill_agent && 
		! agent_is_installed && 
		install_agent_process.state () == QProcess::NotRunning
	) {
		if (QFile::exists ("/etc/systemd/system/multi-user.target.wants/vst_agent_blue.service")) {
			agent_is_installed = true;
		}
		else {
			logger.write_line ("G2MF33EU Installing system agent in a separate process");
			switch (Platform::get ()) {
			case Platform::Platform::Nuc:
				install_agent_process.start ("sudo", QStringList {
					"bash",
					"installed-version/AlertWatch/install-vst-agent-x86_64.bash",
				});
				break;
			case Platform::Platform::Persee:
				install_agent_process.start ("sudo", QStringList {
					"bash",
					"installed-version/AlertWatch/install-vst-agent-arm.bash",
				});
				break;
			case Platform::Platform::PerseePlus:
				install_agent_process.start ("sudo", QStringList {
					"bash",
					"installed-version/AlertWatch/install-vst-agent-persee-plus.bash",
				});
				break;
			}
		}
	}
	
	refresh_remote_reboot (now);
	refresh_hostname ();
}

void Watchdog::refresh_hostname () {
	if (config.enable_unique_hostname) {
		if (! tried_to_set_hostname) {
			tried_to_set_hostname = true;
			
			const QString name = "vstalert-" + config.serial_number;
			const auto rc = QProcess::execute ("hostnamectl", QStringList {
				"set-hostname",
				name,
			});
			
			// Return code of hostnamectl, should be 0 if it succeeded.
			logger.write_line ("JXNEDMDJ hostnamectl = " + to_string (rc));
		}
	}
	else {
		tried_to_set_hostname = false;
	}
}

void Watchdog::refresh_remote_reboot (int64_t now) {
	if (
		now > 5 * 60 * 1000 && 
		instance_id == config.system_reboot && 
		! config.system_reboot.isEmpty ()
	) {
		set_reboot_reason_and_stop(ERebootReason::Remote_Request, PersistentMetrics::StopReason::RemoteReboot);
		start_healthcheck_poll_with_reboot();
		return;
	}
}

void Watchdog::start_sensor_reset () 
{
	switch (config.get_sensor_reset_caution ()) {
		case SensorResetCaution::Never:
			camera_logger.line (io_thread, "7Q674TXR AW not resetting sensor - reset caution is Never");
			decision_input.sensor_is_ready = true;
			break;
		default:
			// First check on lsusb
			{
				if (detected_cameras.timed_out) {
					camera_logger.line (io_thread, "CMIOIIFF lsusb timed out");
				}
			}
			
			if (detected_cameras.orbbec_astra) {
				camera_logger.line (io_thread, "X4PFJ5PA AW detected Astra (orbbec_24)");
				// We don't have a way to reset the Astra.
				// The reason we reset the Kinect is that the Kinect seems to behave
				// oddly if you treat it as a webcam and a depth camera in different
				// apps, and there is a certain sequence of events that can soft-brick it
				// so it needs a power cycle.
				// This doesn't apply to Astras.
				
				decision_input.sensor_is_ready = true;
			}
			else if (detected_cameras.orbbec_astra_pro_plus) {
				camera_logger.line (io_thread, "2FSGFFTX AW detected Astra Pro Plus (orbbec_25)");
				decision_input.sensor_is_ready = true;
			}
			else if (detected_cameras.azure_kinect) {
				camera_logger.line (io_thread, "LLE7HF7L AW resetting Kinect");
				metrics.sensor_reset_count += 1;
				
				reset_sensor_process.setProcessChannelMode (QProcess::MergedChannels);
				reset_sensor_process.start ("AzureKinectFirmwareTool", QStringList ("-r"));
				TracyMessageL ("LLE7HF7L Resetting Kinect...");
				
				// reset_sensor_process.closeReadChannel (QProcess::StandardOutput);
				// reset_sensor_process.closeReadChannel (QProcess::StandardError);
				decision_input.running_sensor_reset = true;
			}
			else if(detected_cameras.femto_bolt || detected_cameras.femto_mega) {
				decision_input.sensor_is_ready = true;
			}
			else {
				camera_logger.line (io_thread, "I4S2CA37 AW detected no cameras");
			}
			
			break;
	}
}

void Watchdog::write_ontime () {
	const auto instance_id_std = instance_id.toUtf8 ().toStdString ();
	const auto now = alertwatch_monotonic_time ();
	
	PersistentMetrics::aw_ontime_write (instance_id_std, now);
	const auto aw_ontime = PersistentMetrics::aw_ontime_read (instance_id_std, now);
	last_status.set (EStatusField::SystemOnTime, aw_ontime / 1000);
	// cout << "aw_ontime: " << aw_ontime << endl;
}

void Watchdog::disable_numpads_process_finished (int exitCode, QProcess::ExitStatus exitStatus) {
	if (config.show_numpad_debug) {
		//qDebug() << "disable-numpads exit code" << exitCode;
	}
	if (exitStatus == QProcess::NormalExit && exitCode == 0) {
		// Then we disabled all known connected numpads, great
		need_to_disable_numpads = false;
	}
}

void Watchdog::reset_sensor_process_finished (int exit_code, QProcess::ExitStatus status) {
	decision_input.running_sensor_reset = false;
	const QByteArray output = reset_sensor_process.readAllStandardOutput ();
	if (exit_code == 0 && status == QProcess::NormalExit) {
		TracyMessageL ("Sensor is ready because reset_sensor_process finished");
		camera_logger.line (io_thread, "NTN7HVUS Kinect to AW: reset succeeded");
		decision_input.sensor_is_ready = true;
		last_status.set (EStatusField::LastSensorResetSucceeded, true);
		sensor_reset_consecutive_failures = 0;
		//decision_input.last_sensor_reset_failed = false;
		Singleton<RebootReasonMgr>::Instance().set_reboot_fix(ERebootReason::Sensor_Loss, true);
	}
	else {
		//decision_input.last_sensor_reset_failed = true;
		camera_logger.line (io_thread, "ZU6VC3RF Kinect to AW: reset failed");
		last_status.set (EStatusField::LastSensorResetSucceeded, false);
		sensor_reset_consecutive_failures += 1;
		PersistentMetrics::count_event (PersistentMetrics::Event::SensorResetFailed);
	}
}

size_t write_callback (char * ptr, size_t, size_t nmemb, void * userdata) 
{
	QByteArray * that = static_cast <QByteArray *> (userdata);
	
	constexpr bool debug_curl = false;
	if (debug_curl) {
		qDebug() << "Writing into curl";
	}
	
	that->append (ptr, nmemb);
	return nmemb;
}

size_t header_callback (char *buffer, size_t, size_t nitems, void * userdata) 
{
	QVector <string> * that = static_cast <QVector <string> *> (userdata);
	
	if (that->size () >= 64) {
		// Too many headers buffered already - error
		return 0;
	}
	
	that->push_back (string (buffer, nitems));
	
	return nitems;
}

struct HeartbeatReplyHeaders {
	string x_client_action;
	string x_credentials;
	
	explicit HeartbeatReplyHeaders (const QVector <string> & headers) 
	{
		const string x_client_action_key ("X-ClientAction");
		const string x_credentials_key ("X-Credentials");
		
		for (const auto & header: headers) {
			try_match_header (header, x_client_action_key, x_client_action);
			try_match_header (header, x_credentials_key, x_credentials);
		}
	}
	
	bool should_rotate_keys () const {
		return 
			! x_credentials.empty ()
		;
	}
	
	// This is gross and I wish QtCurl did it for me.
	
	static bool try_match_header (const string & header, const string & key, string & output) 
	{
		if (header.compare (0, key.size (), key) == 0) {
			output = header.substr (key.size () + 2);
			return true;
		}
		else {
			return false;
		}
	}
};

void Watchdog::got_heartbeat_reply (const string& resp, CURLcode curl_code, long http_code, const string& ip, const double& download_bitrate, const double& upload_bitrate) {
	last_status.set (EStatusField::NotificationsServerIp, ip);
	last_curl_code = std::to_string (curl_code);
	last_http_code = std::to_string (http_code);
	Singleton<RebootReasonMgr>::Instance().set_reboot_fix(ERebootReason::Network_Loss, true);

	healthcheck_manager.set_bitrates(download_bitrate, upload_bitrate);
	stringstream response_ss;
	response_ss << "3T7LGYV7 Received response from main server: CURLE " << static_cast<int>(curl_code) << ", HTTP " << http_code << "\n";
	heartbeat_curl_logger.line(io_thread, response_ss.str());
	
	if (curl_code == CURLE_OK) {//} && http_code == 200) {
		// If we got an OK from curl and HTTP 200 then the WiFi is probably working
		if (try_to_connect_wifi) {
			if (config.wifi.show_wifi_debug) {
				qDebug() << "Got CURLE_OK and HTTP 200 from heartbeat reply, WiFi must be good";
			}
			wifi_logger.line (io_thread, response_ss.str());
		}
		try_to_connect_wifi = false;
		
		if (config.show_http_traffic && config.show_polling_debug) {
			cout << resp;
		}

		// qDebug() << "HTTP Response Body: " << heartbeatReplyBuffer;
		// Save HTTP response to json file
		if (! writeStdStringToFile ("/run/virtualert/aw_notifications_response_body.json", resp)) {
			cerr << "Can't make HTTP response json file" << endl;
		}
		
		const HeartbeatReplyHeaders hdrs (heartbeat_reply_headers);
		if (hdrs.should_rotate_keys ()) {
			if (config.key_rotation_2.show_debug) {
				//cerr << "Server wants us to rotate to " << hdrs.x_credentials << endl;
			}
			
			if (config.key_rotation_2.enable) {
				json j;
				try {
					j = json::parse (hdrs.x_credentials);
				}
				catch (const nlohmann::json::exception &) {
					cerr << "Can't parse X-Credentials JSON" << endl;
				}
				
				if (! j.is_object ()) {
					cerr << "X-Credentials JSON is not object" << endl;
				}
				
				const auto iter = j.find ("CLIENT_SECRET");
				if (iter == j.end ()) {
					cerr << "X-Credentials JSON missing CLIENT_SECRET key" << endl;
				}
				
				const auto value = *iter;
				
				if (! value.is_string ()) {
					cerr << "CLIENT_SECRET is not a string" << endl;
				}

				const string new_key = static_cast<std::string> (value);

				if (config.key_rotation_2.show_debug) {
					cerr << "Saving new key: " << new_key << endl;
				}
				
				api_key_manager_notifications.save_key (config.heartbeat_https_endpoint.toUtf8 (), new_key);
			}
		}

		handle_heartbeat_reply (resp);
		
		const auto round_trip_ms = last_heartbeat_reply_time - alertwatch_heartbeat_send_time;
		
		metrics.heartbeat_histo.add_sample (round_trip_ms);
	}
	else {
		udp_ping_config_server ();

		// If we get something other than CURLE_OK and 200, check the WiFi just in case
		if (! try_to_connect_wifi) {
			if (config.wifi.show_wifi_debug) {
				qDebug( ) << "Heartbeat reply wasn't good, trying to reconnect WiFi";
			}
			wifi_logger.line (io_thread, response_ss.str());
		}
		try_to_connect_wifi = true;
	}
	
	heartbeatReplyBuffer.clear ();
}

// callback function of regular messages to healthcheck endpoint that send every 30s
void Watchdog::got_healthcheck_heartbeat_reply (const string& resp, CURLcode curl_code, long http_code, const string& ip, const double& download_bitrate, const double& upload_bitrate) {
	healthcheck_manager.set_bitrates(download_bitrate, upload_bitrate);
	if (config.show_http_traffic && config.show_polling_debug) {
		cout << "Healthcheck Endpoint: " << std::to_string(curl_code) << " " << std::to_string(http_code) << endl;
	}
}

// callback function of sd_read_only message to healthcheck endpoint before a reboot
void Watchdog::got_healthcheck_heartbeat_reply_reboot (CURLcode curl_code, long http_code) {
	if (config.show_http_traffic && config.show_polling_debug) {
		cout << "Healthcheck Endpoint with reboot: " << std::to_string(curl_code) << " " << std::to_string(http_code) << endl;
	}
	reboot (reboot_reason, stop_reason);
}

void Watchdog::got_update_server_reply (const string& resp, CURLcode curl_code, int64_t http_code) {

	last_status.set (EStatusField::UpdateLastHttpCode, http_code);
	
	// HTTP code can be 404 if there's no command - Just an annoying thing
	// about the update endpoint
	
	if (curl_code != 0) {
		return;
	}
	
	if (http_code == 200) {
		if (config.show_http_traffic) {
			cout << resp;
		}
		
	update_server_expected_version = QString::fromStdString(resp).trimmed();

	if (! update_server_expected_version.startsWith ("v")) {
			updater_debug ("CQ6RUXWV Expected version doesn't start with lowercase `v`. Is this right?");
		}
	}
	else if (http_code == 404) {
		update_server_expected_version = "";
		updater_debug (("BWXVT5TU Updater response, curl = " + to_string (curl_code) + ", http = " + to_string (http_code)).c_str ());
		updater_debug ("C4MXS447 Cleared update_server_expected_version");
	}
}

void Watchdog::usb_updater_watchdog() {
	// try to find a usb-updater in the usb mount dir
	if (usb_monitor.find_usb_updater() != 0) {
		// qDebug() << "USB-updater not connected";
		usb_monitor.reset_update_progress();
		return;
	}
	if (! usb_monitor.usb_updater_connected()) {
		usb_updater_expected_version = "";
		return;
	}

	// as long as a usb updater is connected, try to do the updates (version, config settings, dynamic settings, ...)
	qDebug() << "USB-updater connected";

	// Alert settings update from usb
	if (usb_monitor.settings_update_status == USBUpdaterStatus::NotStarted) {
		usb_monitor.update_progress("Applying Settings"); // update progress to VA
		const auto mock_acs_reply_str = usb_monitor.get_string_from_json("cloud-configs/" + config.serial_number + ".json", "acs_reply");
		if (mock_acs_reply_str != nullopt) {
			got_mock_usb_config_reply(mock_acs_reply_str.value());
		} else {
			usb_monitor.settings_update_status = USBUpdaterStatus::Ignored;
			usb_monitor.log("4ZNJRJU3 settings update error. Failed to get mock_acs_reply_str.");
		}
	}

	// Alert version update from usb 
	if (usb_monitor.version_update_status == USBUpdaterStatus::NotStarted) {
		usb_monitor.update_progress("Updating Software"); // update progress to VA
		const auto expected_version = usb_monitor.get_string_from_json("alert-update-configs/" + config.serial_number + ".json", "expected_version");
		if (expected_version != nullopt) {
			usb_updater_expected_version = expected_version.value();
			qDebug() << "USB-updater expected version: " << usb_updater_expected_version;
			// mark version update done if not request
			if (usb_updater_expected_version.isEmpty() || usb_updater_expected_version == actual_version) {
				usb_monitor.version_update_status = USBUpdaterStatus::Ignored;
				usb_monitor.log("AD2PREFM Ignored alert version update from USB");
			} else {
				usb_monitor.version_update_status = USBUpdaterStatus::InProgress;
			}
		} else {
			usb_monitor.version_update_status = USBUpdaterStatus::Ignored;
			usb_monitor.log("X7XDF5GS Version update error. Failed to get expected_version from usb.");
		}
	}
	// control updater here as the states changes (start, stop, flipversion)
	handle_auto_updates();

	// Write the hb_json to usb-updater (every 2 seconds)
	const auto new_nonce = cloud_config.nonces.make_new_nonce();
	const auto hb_json = make_config_json(new_nonce);
	usb_monitor.write_hb_json(hb_json);

	usb_monitor.log("Updater Status: " + usb_monitor.updater_status_to_string(usb_monitor.settings_update_status) + " " + usb_monitor.updater_status_to_string(usb_monitor.version_update_status));

	// Both version update and settings update finished
	if (usb_monitor.settings_update_status != USBUpdaterStatus::NotStarted 
		&& usb_monitor.version_update_status != USBUpdaterStatus::NotStarted
		&& usb_monitor.version_update_status != USBUpdaterStatus::InProgress
	) {
		if (usb_monitor.get_enable_sync_vstsd()) {
			// Start a process to copy the "VST_SD" dir to usb-updater-drive
			if (sync_vst_sd_process.state() == QProcess::NotRunning) {
				const QString time_stamp = QDateTime::currentDateTime().toString("yyyy-MM-dd_hh-mm-ss");
				const QString destination_dir = usb_monitor.get_usb_updater_repo() + "/vst_sd/" + time_stamp;
				if (! QDir().mkpath(destination_dir)) {
					usb_monitor.log("Fails to create VST_SD sync destination dir");
					usb_monitor.update_progress("Retrieving Logs: Failed");
					usb_monitor.exit_usb_updater();
					return;
				}
				const QString destination = destination_dir + "/" + config.serial_number + ".tar.gz";

				usb_monitor.num_compressed_files = 0;
				usb_monitor.num_files_to_compress = usb_monitor.count_files_and_dirs("/home/vst/VirtuSense/VirtuAlert/VST_SD"); 

				// use "split" to split large files to 3GB chunks. (USB fs has a file limitation of 4GB)
				const QString cmd = "tar -cvzf - -C /home/vst/VirtuSense/VirtuAlert VST_SD | split -b3G - " + destination;
				sync_vst_sd_process.start("bash", QStringList() << "-c" << cmd);
				usb_monitor.log_and_play_audio("Start to copy VST_SD", EAudio::retrieving_logs);
			}
		} else {
			usb_monitor.exit_usb_updater();
		}
	}
}

void Watchdog::sync_vst_sd_process_output_ready () {
	// Read std output of copying VST_SD to usb-updater-drive process
	// Commands output progress or diagnostic information to STDERR, not STDOUT
	const QByteArray output = sync_vst_sd_process.readAllStandardError ();
	const QStringList output_list = QString(output).split("\n");
	foreach (QString line, output_list) {
		line = line.trimmed();
		if (!line.isEmpty()) {
			usb_monitor.num_compressed_files++;
		}
	}
	double progress_percent = 100;
	if (usb_monitor.num_files_to_compress != 0) {
		progress_percent = (static_cast<double>(usb_monitor.num_compressed_files) / usb_monitor.num_files_to_compress) * 100;
	}
	usb_monitor.update_progress(QString("Retrieving Logs (%1%)").arg(QString::number(progress_percent, 'f', 2))); // update progress to VA
}

void Watchdog::sync_vst_sd_process_finished (int exit_code, QProcess::ExitStatus status) {
	// Finished copying VST_SD to usb-updater-drive
	if (exit_code == 0 && status == QProcess::NormalExit) {
		usb_monitor.log_and_play_audio("Successfully copied VST_SD. All Process Complete.", EAudio::everything_complete);
	} else {
		usb_monitor.log("Failed to copy VST_SD. " + sync_vst_sd_process.readAllStandardError().toStdString());
	}
	usb_monitor.exit_usb_updater();
}

void Watchdog::start_update_poll () {
	// The notification endpoint overrides the update server updates
	
	const auto now = alertwatch_monotonic_time ();
	const auto should_start = update_curl.decide (now) == ETimeoutActions::Start;
	
	if (! should_start) {
		return;
	}
	
	auto url = (config.updater_repo + "/" + config.serial_number).toStdString ();
  	auto passwd = config.updater_creds.toStdString();

  	sendUpdate(
		url, passwd,
		[this](const string& resp, CURLcode rc, long httpResponseCode) {
    		got_update_server_reply(resp, rc, httpResponseCode);
  		}
	);
  	handle_auto_updates ();
}

QByteArray Watchdog::get_last_heartbeat () const {
	if (alert_process.state () == QProcess::NotRunning || va_heartbeat_state.get_last_heartbeat ().isEmpty ()) {
		return get_idle_heartbeat (config);
	}
	else {
		return va_heartbeat_state.get_last_heartbeat ();
	}
}

void Watchdog::start_heartbeat_poll () {
	const auto now = alertwatch_monotonic_time ();

	// Send heartbeat to notification(main) server
  	const auto hb_json = make_heartbeat_json (
    	get_last_heartbeat (),
    	actual_version.toUtf8 ().toStdString ()
  	);
  	if (config.show_http_traffic && config.show_polling_debug) {
    	qDebug () << hb_json;
  	}
  	if (! writeStdStringToFile ("/run/virtualert/aw_notifications_request_body.json", hb_json.toStdString())) {
    	cerr << "Can't make HTTP request json file" << endl;
  	}
	const vector<string> hb_headers = {
		"Content-Type: application/json", 
    	"cache-control: no-cache",
		"X-ApiKey: " + api_key_manager_notifications.get_key_main().toStdString()
	};
	sendHeartbeat(
		config.heartbeat_https_endpoint.toStdString(),
		hb_json.toStdString(),
		hb_headers,
		[this](const string& resp, CURLcode rc, long httpResponseCode, const string& ip, const double& download_bitrate, const double& upload_bitrate) {
			got_heartbeat_reply(resp, rc, httpResponseCode, ip, download_bitrate, upload_bitrate);
  		}
	);
	stringstream ss;
	ss << "TV3H44Z6 Sent hb to main server: " << hb_json.toStdString();
	heartbeat_curl_logger.line(io_thread, ss.str());

	alertwatch_heartbeat_send_time = now;
    std::thread th_healthcheck([&] {start_healthcheck_poll();});
    th_healthcheck.detach();
}

void Watchdog::start_healthcheck_poll () {
	const auto now = alertwatch_monotonic_time ();
	if (healthcheck_curl.decide(now) == ETimeoutActions::Start) {
		// Send healthcheck result to notification server healthcheck endpoint every 30s
		const auto healthcheck_hb_json = make_healthcheck_heartbeat_json();
		if (config.show_http_traffic && config.show_polling_debug) {
			qDebug () << healthcheck_hb_json;
		}
		const vector<string> healthcheck_hb_headers = {
			"Content-Type: application/json",
			"X-ApiKey: " + api_key_manager_notifications.get_key_healthcheck().toStdString(),
			"X-SerialNo: " + config.serial_number.toStdString(),
			"X-Action: sensor_healthcheck"
		};
		sendHeartbeat(
			config.heartbeat_healthcheck_endpoint.toStdString(),
			healthcheck_hb_json.toStdString(),
			healthcheck_hb_headers,
			[this](const string& resp, CURLcode rc, long httpResponseCode, const string& ip, const double& download_bitrate, const double& upload_bitrate) {
				got_healthcheck_heartbeat_reply(resp, rc, httpResponseCode, ip, download_bitrate, upload_bitrate);
			}
		);
	}
}

void Watchdog::start_healthcheck_poll_with_reboot () {
	const auto now = alertwatch_monotonic_time ();
	const auto healthcheck_hb_json = make_healthcheck_heartbeat_json();
	if (config.show_http_traffic && config.show_polling_debug) {
		qDebug () << healthcheck_hb_json;
	}
	const vector<string> healthcheck_hb_headers = {
		"Content-Type: application/json",
		"X-ApiKey: " + api_key_manager_notifications.get_key_healthcheck().toStdString(),
		"X-SerialNo: " + config.serial_number.toStdString(),
		"X-Action: sensor_healthcheck"
	};
	sendHeartbeatReboot(
		config.heartbeat_healthcheck_endpoint.toStdString(),
		healthcheck_hb_json.toStdString(),
		healthcheck_hb_headers,
		[this](CURLcode rc, long httpResponseCode) {
			got_healthcheck_heartbeat_reply_reboot(rc, httpResponseCode);
		}
	);
}

bool decide_dropbear (optional <int64_t> enable_until) {
	if (! Platform::has_dropbear ()) {
		return false;
	}
	
	int64_t until = 0;
	if (auto o = enable_until) {
		until = *o;
	}
	else {
		return false;
	}
	
	const auto now = QDateTime::currentDateTimeUtc ().toMSecsSinceEpoch () / 1000;
	if (now >= until) {
		return false;
	}
	
	return true;
}

void Watchdog::tick_dropbear () {
	// cerr << "tick_dropbear" << endl;
	const bool dropbear_should_be_on = decide_dropbear (sshd_enable_until);
	
	const auto dropbear_is_on = dropbear_process.state () != QProcess::NotRunning || ptth_quic_process.state () != QProcess::NotRunning;
	last_status.set (EStatusField::DropbearIsOn, dropbear_is_on);
	
	if (dropbear_should_be_on && ! dropbear_is_on) {
		//cerr << "dropbear_process.start" << endl;
		
		const auto dropbearkey_exe = QString ("installed-version/dropbear/dropbearkey.") + Platform::arch_name ();
		QProcess::execute (dropbearkey_exe, QStringList {
			"-t", "rsa",
			"-f", "alert_watch_persistent/id_dropbear",
		});
		
		{
			auto home = QDir::home ();
			home.mkdir (".ssh");
			// Ew
			QProcess::execute ("chmod", QStringList {
				"700",
				home.path () + "/.ssh/"
			});
			
			QProcess::execute ("chmod", QStringList {
				"700",
				home.path (),
			});
			
			QFile f (home.path () + "/" + config.ssh_authorized_keys_file);
			f.open (QFile::WriteOnly);
			f.setPermissions (QFileDevice::ReadOwner | QFileDevice::WriteOwner);
			
			for (const string key: sshd_authorized_keys) {
				f.write (key.data (), key.size ());
				f.write ("\n");
			}
		}
		
		metrics.dropbear_launch_count += 1;
		const auto dropbear_exe = QString ("installed-version/dropbear/dropbear.") + Platform::arch_name ();
		dropbear_process.start (dropbear_exe, QStringList {
			"-p", "2000",
			"-E",
			"-F",
			"-r", "alert_watch_persistent/id_dropbear",
		});
		
		QStringList ptth_quic_args {
			"ptth_quic_end_server",
			"--relay-addr", config.ptth_quic_relay_addr,
			"--server-id", config.serial_number,
			"--cert-url", config.ptth_quic_cert_url,
		};
		
		if (config.ptth_quic_use_tcp) {
			ptth_quic_args.push_back ("--use-udp-over-tcp");
			ptth_quic_args.push_back ("true");
		}
		
		ptth_quic_process.start (config.ptth_exe, ptth_quic_args);
	}
	else if (! dropbear_should_be_on && dropbear_is_on) {
		//cerr << "dropbear_process.kill" << endl;
		dropbear_process.terminate ();
		ptth_quic_process.terminate ();
		dropbear_process.kill ();
		ptth_quic_process.kill ();
	}
}

void Watchdog::hang_checkpoint (const char * name) {
	const auto hang_opt = hang_checker.update (alertwatch_monotonic_time (), name);
	
	if (const auto hang = hang_opt) {
		hang_logger.line (io_thread, string ("from ") + hang->from + " to " + hang->to + " for " + to_string (hang->duration_ms) + " ms");
	}
}

PersistentMetrics::StartReason Watchdog::decide_start_reason () const {
	if (launch_options.just_crashed) {
		return PersistentMetrics::StartReason::Relaunched;
		qDebug() << "Just re-launched from crash or update";
	}
	else if (! launch_options.crash_recovery) {
		return PersistentMetrics::StartReason::Manual;
	}
	else if (last_run.existed) {
		return PersistentMetrics::StartReason::UpdatedFromOldVersion;
	}
	else if (SystemInfo::get_kernel_uptime () >= 10 * 60) {
		return PersistentMetrics::StartReason::UpdatedFromOldVersion;
	}
	else {
		return PersistentMetrics::StartReason::PowerOn;
	}
}

bool Watchdog::check_astra_bad () const {
	QProcess p;
	QProcessEnvironment env = QProcessEnvironment::systemEnvironment ();
	env.insert ("LD_LIBRARY_PATH", Platform::vst_alert_ld_library_path ());
	env.insert ("DISPLAY", config.vst_alert_display);
	p.setProcessEnvironment (env);
	p.start ("installed-version/Alert/VirtuAlertOrbbec", QStringList {
		"--run-astra-test",
	});
	
	if (! p.waitForFinished (10000)) {
		p.kill ();
		return true;
	}
	
	if (p.exitStatus () != QProcess::NormalExit) {
		return true;
	}
	
	if (p.exitCode () != 0) {
		return true;
	}
	
	return false;
}

void Watchdog::update_astra_bad () {
	// Search for 6JI5SUDM on the wiki.
	
	if (! Platform::check_astra ()) {
		return;
	}
	
	const auto was_already_bad = error_codes.astra_bad;
	
	if (! check_astra_bad ()) {
		// The Astra is fine
		error_codes.astra_bad = false;
		last_status.set (EStatusField::AstraBad, error_codes.astra_bad);
		return;
	}
	
	// The Astra is bad.
	
	error_codes.astra_bad = true;
	last_status.set (EStatusField::AstraBad, error_codes.astra_bad);
	
	if (! was_already_bad) {
		camera_logger.line (io_thread, "K66AO2GZ Astra is bad. This AW instance won't launch VA.");
		logger.write_line ("K66AO2GZ Astra is bad. This AW instance won't launch VA.");
	}
}

void Watchdog::send_hw_watchdog_command(HW_Watchdog::CommandType command)
{
	if(exiting || QFile::exists ("/dev/vst-display")){
		return;
	}
	hw_watchdog_manager.tick(HW_Watchdog::TickArgs{
		alertwatch_monotonic_time(),
		SystemInfo::get_kernel_uptime(),
		HW_Watchdog::Config{
			config.enable_hw_watchdog,
			config.watchdog_kernel_uptime_threshold_s,
			config.hw_watchdog_pet_interval,
			config.hw_watchdog_check_uptime_interval,
			Platform::vst_alert_ld_library_path(),
			command
		}
	});
}

json Watchdog::perform_healthcheck() {
	healthcheck_manager.set_va_heartbeats(va_heartbeat_state.get_parsed_heartbeats());
	healthcheck_manager.set_video_call_status(decision_input.server_video_command);
	healthcheck_manager.set_reboot_reason(Singleton<RebootReasonMgr>::Instance().get_reason_str(reboot_reason));
	healthcheck_manager.set_now(alertwatch_monotonic_time());
	const auto result = healthcheck_manager.run_healthcheck();
	
	healthcheck_manager.log_healthcheck(result);
	return result;
}

// pre-condition: input ntp servers are split by commas "server1,server2,server3".
bool Watchdog::set_ntp_servers(std::string ntp_servers) {
	const string file_path = "/etc/systemd/timesyncd.conf";
	// 0. clean up the input string
	try {
		ntp_servers.erase(remove_if(ntp_servers.begin(), ntp_servers.end(), ::isspace), ntp_servers.end());
		replace(ntp_servers.begin(), ntp_servers.end(), ',', ' ');
	} catch (const exception & e) {
		logger.write_line(string("set_ntp_servers: ") + e.what());
		return false;
	}
	// 1. read the file and add the modified content to a buffer
	ifstream ntp_config(file_path);
	if (!ntp_config.is_open()) {
		logger.write_line("set_ntp_servers: fails to open and read file /etc/systemd/timesyncd.conf");
		return false;
	}
	stringstream buffer;
	string line;
	try {
		while (getline(ntp_config, line)) {
			if (line.rfind("#NTP=", 0) != std::string::npos || line.rfind("NTP=", 0) != std::string::npos) {
				if (!ntp_servers.empty()) {
					buffer << "NTP=" << ntp_servers << endl;
				} else {
					buffer << "#NTP=" << endl;
				}
			} else {
				buffer << line << endl;
			}
		}
		ntp_config.close();
	} catch (const exception & e) {
		logger.write_line(string("set_ntp_servers: ") + e.what());
		return false;
	}
	// 2. write to a temp file
	const string file_path_temp = "/tmp/timesyncd.conf";
	ofstream new_ntp_config(file_path_temp);
	if (!new_ntp_config.is_open()) {
		logger.write_line("set_ntp_servers: fails to open and write file /tmp/timesyncd.conf");
		return false;
	}
	try {
		new_ntp_config << buffer.str();
		new_ntp_config.close();
	} catch (const exception & e) {
		logger.write_line(string("set_ntp_servers: ") + e.what());
		return false;
	}
	// 3. copy the temp file to a partial file
	const QString file_path_partial = "/etc/systemd/timesyncd.conf.partial";
	QProcess cp;
	cp.start("sudo", QStringList{"cp", QString::fromStdString(file_path_temp), file_path_partial,});
	if (!cp.waitForFinished(5000)) {
		logger.write_line("set_ntp_servers: cp temp file to /etc/systemd/timesyncd.conf.partial timeout");
		cp.kill();
		return false;
	}
	if (cp.exitCode() != 0) {
		logger.write_line("set_ntp_servers: cp temp file to /etc/systemd/timesyncd.conf.partial failed");
		return false;
	}
	// 4. replace the original file with the partial file
	QProcess mv;
	mv.start("sudo", QStringList{"mv", "-f", file_path_partial, QString::fromStdString(file_path),});
	if (!mv.waitForFinished(5000)) {
		logger.write_line("set_ntp_servers: mv partial file to /etc/systemd/timesyncd.conf timeout");
		mv.kill();
		return false;
	}
	if (mv.exitCode() != 0) {
		logger.write_line("set_ntp_servers: mv partial file to /etc/systemd/timesyncd.conf failed");
		return false;
	}
	return true;
}

void Watchdog::set_reboot_reason_and_stop (ERebootReason input_reboot_reason, PersistentMetrics::StopReason input_stop_reason) {
	reboot_reason = input_reboot_reason;
	stop_reason = input_stop_reason;
}

void Watchdog::power_cycle() {
    int fd = open("/dev/vst-watchdog", O_RDWR | O_NOCTTY); // Replace with your serial port name

    if (fd == -1) {
        std::cerr << "Could not open serial port" << std::endl;
        lastPowerCycleSuccessful = false;
        return;
    }

    struct termios options;
    if (tcgetattr(fd, &options) != 0) {
        std::cerr << "Failed to get terminal attributes" << std::endl;
        close(fd);
        lastPowerCycleSuccessful = false;
        return;
    }

    cfsetispeed(&options, B115200); // Set input baud rate
    cfsetospeed(&options, B115200); // Set output baud rate

    if (tcsetattr(fd, TCSANOW, &options) != 0) {
        std::cerr << "Failed to set terminal attributes" << std::endl;
        close(fd);
        lastPowerCycleSuccessful = false;
        return;
    }

    std::string cmd("AT+TMR=1");
    ssize_t bytesWritten = write(fd, cmd.c_str(), cmd.size()); // Send command
    close(fd);

    if (bytesWritten != static_cast<ssize_t>(cmd.size())) {
        std::cerr << "Failed to write full command to serial port" << std::endl;
        lastPowerCycleSuccessful = false;
        return;
    }
    lastPowerCycleSuccessful = true;
}


void Watchdog::initialize_auth_key() {
	std::string filePath = "/home/vst/VirtuSense/VirtuAlert/auth-key.json";
    std::string authKey = "";
	std::string acknowledgement = "unsuccessful";
    std::string serialNumber = config.serial_number.toStdString();
	std::cerr << "Serial # ::  " << config.serial_number.toStdString() << std::endl;
	std::string url_auth_key = "https://connectorapi.vstintegration.com/api/ConnectorEngine/CreateAuthKey";
    if (!is_authkey_stored(filePath, serialNumber, authKey, acknowledgement)) {
        nlohmann::json messageBody = {
            {"organizationName", "NUC"},
            {"requestType", "AuthKey"},
            {"deviceId", serialNumber}
        };
		std::cerr << "Auth key message body ==> " << messageBody.dump() << std::endl;
        //std::string url_auth_key = "https://demo-connectorapi.vstintegration.com/api/ConnectorEngine/CreateAuthKey";
        std::string auth_key_response = sendDisplay(url_auth_key, messageBody.dump());
        std::cerr << "Auth key response ==> " << auth_key_response << std::endl;
		nlohmann::json responseJson = {};
		try {
			responseJson = nlohmann::json::parse(auth_key_response);
		} catch (nlohmann::json::parse_error& e) {
			std::cerr << "JSON parse error: " << e.what() << std::endl;
		} catch (nlohmann::json::out_of_range& e) {
			std::cerr << "JSON out of range error: " << e.what() << std::endl;
		} catch (nlohmann::json::type_error& e) {
			std::cerr << "JSON type error: " << e.what() << std::endl;
		} catch (...) {
			std::cerr << "An unknown error occurred while parsing JSON." << std::endl;
		}
        
        if (responseJson.contains("responseCode") && responseJson["responseCode"] == 200) {
            if (responseJson.contains("authKey")) {
				authKey = static_cast<std::string> (responseJson["authKey"]);
				save_authkey_to_file (filePath, serialNumber, authKey, true, acknowledgement);
				messageBody = {
					{"organizationName", "NUC"},
					{"requestType", "KeyAcknowledgement"},
					{"deviceId", serialNumber},
					{"authKey", authKey}
				};
				std::string auth_key_response = sendDisplay(url_auth_key, messageBody.dump());
				nlohmann::json responseJson = nlohmann::json::parse(auth_key_response);
				if (responseJson.contains("responseCode") && responseJson["responseCode"] == 200) {
					if (responseJson.contains ("message") && responseJson["message"].get<std::string> () == "Success") {
						acknowledgement = "successful";
						save_authkey_to_file(filePath, serialNumber, authKey, true, acknowledgement);
						std::cerr << "Auth key is acknowledged." << std::endl;
					}
				}
            } else {
                std::cerr << "Auth key not found in the response." << std::endl;
            }
        } else {
            std::cerr << "Failed to obtain auth key. Response: " << auth_key_response << std::endl;
        }
    } else {
        std::cerr << "Auth key is already stored." << std::endl;
		nlohmann::json messageBody = {
			{"organizationName", "NUC"},
			{"requestType", "KeyAcknowledgement"},
			{"deviceId", serialNumber},
			{"authKey", authKey}
		};
		if(acknowledgement != "successful") {
			std::string auth_key_response = sendDisplay(url_auth_key, messageBody.dump());
			std::cerr << "Auth key response:: " << auth_key_response << std::endl;
			nlohmann::json responseJson = {};
			try {
				responseJson = nlohmann::json::parse(auth_key_response);
			} catch (nlohmann::json::parse_error& e) {
				std::cerr << "JSON parse error: " << e.what() << std::endl;
			} catch (nlohmann::json::out_of_range& e) {
				std::cerr << "JSON out of range error: " << e.what() << std::endl;
			} catch (nlohmann::json::type_error& e) {
				std::cerr << "JSON type error: " << e.what() << std::endl;
			} catch (...) {
				std::cerr << "An unknown error occurred while parsing JSON." << std::endl;
			}
			if (responseJson.contains("responseCode") && responseJson["responseCode"] == 200) {
				save_authkey_to_file(filePath, serialNumber, authKey, true, "successful");
				std::cerr << "Auth key is acknowledged." << std::endl;
			}
		}

    }
}

bool Watchdog::is_authkey_stored(const std::string& filePath, const std::string& serialNumber, std::string& authKey, std::string& acknowledgement) {
    std::ifstream file(filePath);
    if (file.is_open()) {
        nlohmann::json authData;
        file >> authData;
        file.close();

		if (authData.contains ("key_status") && authData["key_status"].get<bool> () == true) {
			authKey = authData["authKey"].get<std::string> ();
			acknowledgement = authData["key_acknowledgement"].get<std::string> ();
			return true;
		}
	} else {
		// File does not exist, create one with empty authKey and key_status set to false
		nlohmann::json authData
			= {{"serial_number", serialNumber},
			   {"authKey", ""},
			   {"key_status", false},
			   {"key_acknowledgement", "unsuccessful"}};
		std::ofstream newFile (filePath);
		if (newFile.is_open ()) {
			newFile << authData.dump (4); // Pretty print with an indent of 4 spaces
			newFile.close ();
		} else {
			std::cerr << "Unable to create file: " << filePath << std::endl;
		}
	}
	return false;
}


void Watchdog::save_authkey_to_file(const std::string& filePath, const std::string& serialNumber, const std::string& authKey, bool keyStatus, std::string acknowledgement) {
    nlohmann::json authData = {
        {"serial_number", serialNumber},
        {"authKey", authKey},
        {"key_status", keyStatus},
		{"key_acknowledgement", acknowledgement}
    };

    std::ofstream file(filePath);
    if (file.is_open()) {
        file << authData.dump(4); // Pretty print with an indent of 4 spaces
        file.close();
    } else {
        std::cerr << "Unable to open file: " << filePath << std::endl;
    }
}

// This function checks if a power cycle can be attempted based on the last logged time.
 // It reads the reboot type log file and checks if the last power cycle was within 24 hours.
 // If it was, it returns false; otherwise, it returns true.
bool Watchdog::canAttemptPowerCycle(int64_t now, const std::string &filePath) {
    try {
        std::ifstream infile(filePath);
        if (infile.is_open()) {
            nlohmann::json j;
            infile >> j;
            infile.close();
            if (j.contains("reboot_type")) {
                int64_t loggedTime = j["reboot_type"].at("power_cycle_time").get<int64_t>();
                int64_t diff = now - loggedTime;
                if (loggedTime > 0 && (diff < (24LL * 60 * 60 * 1000))) {
                    return false;
                }
            }
        }
    } catch (const std::exception &e) {
        std::cerr << "Exception in canAttemptPowerCycle for file " << filePath << ": " << e.what() << std::endl;
    }
    return true;
}


// This function updates the reboot type log with the power cycle status and time.
void Watchdog::updateRebootTypeLog(bool powerCycleStatus,
	std::optional<int64_t> powerCycleTime,
	const std::string &formattedTime,
	const std::string &filePath)
{
	try {
		nlohmann::json rebootType;
		rebootType["power_cycle_status"] = powerCycleStatus;

	if (powerCycleTime.has_value()) {
		rebootType["power_cycle_time"] = powerCycleTime.value();
	}

	if (!formattedTime.empty()) {
		rebootType["power_cycle_time_string"] = formattedTime;
	}

	nlohmann::json j;
	j["reboot_type"] = rebootType;

	std::ofstream outFile(filePath);
	
	if (outFile.is_open()) {
		outFile << j.dump(4);
		outFile.flush();
		outFile.close();
		sync(); // <-- force disk write immediately
	} else {
		std::cerr << "Unable to open file for writing: " << filePath << std::endl;
	}
	} catch (const std::exception &e) {
		std::cerr << "Exception in updateRebootTypeLog for file " << filePath << ": " << e.what() << std::endl;
	}
}

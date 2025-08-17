#include "logger.h"

#include <fstream>
#include <sstream>
#include <vector>

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QNetworkInterface>

#include "Tracy.hpp"

#include "platform.h"
#include "system-info.h"
#include "watchdog-config.h"

using std::ifstream;
using std::string;
using std::stringstream;
using std::to_string;
using std::vector;

// TODO: Make this const static or cache it or ... something?

vector <string> get_status_field_names () {
	// This maps 1:1 with EStatusField in logger.h.
	// If you change one, change the other.
	
	// This is the only place in the code that these strings should appear.
	// If you don't have them, get them from this function.
	
	// Cookie 4WGFOXZU
	
	return vector <string> {
		"version_folder",
		"expected_version",
		"serial_number",
		"machine_id",
		"aw_instance_id",
		
		"kinect_startup",
		"kinect_runtime",
		"astra_bad",
		"error_code",
		
		"aw_server_wants_alert_on",
		"aw_server_wants_video_call",
		"aw_alert_is_on",
		"aw_call_is_on",
		"aw_risk_level",
		"aw_violent_type",
		"ir_receiver",
		"decision_debug",
		
		"aw_last_curl_code",
		"aw_last_http_code",
		
		"notifications_server_ip",
		
		"update_last_http_code",
		
		"wifi_ip_address",
		"wifi_mac_address",
		
		"eth_ip_address",
		"eth_mac_address",
		
		"system_on_time_s",
		
		"cloud_config_used",
		"cloud_config_seen",
		
		"internal_disk_free",
		"sd_card_free",
		"sd_card_id",
		
		"aw_vm_rss",
		"va_vm_rss",
		
		"ptth_is_on",
		"dropbear_is_on",
		"last_sensor_reset_succeeded",
		
		"updater_status",
		"updater_bytes_downloaded",
		"updater_bytes_per_second",
		"updater_run_count",
		
		"aw_monotonic",
		"aw_utc",
		"kernel_uptime",
		
		"va_serial_number",
		"va_last_curl_code",
		"va_last_http_code",
		
		"va_paused",
		"va_monitoring_calibration",
		"va_monitoring_mode",
		"va_view_status",
		
		// Set equal to "aw_monotonic" whenever any of these fields change:
		// va_paused
		// va_monitoring_calibration
		// aw_server_wants_alert_on
		// aw_alert_is_on
		
		"va_last_state_change_time",
		
		"va_frames",
		"va_epoch",
		"va_calendar",
	};
}

AlertStatus::AlertStatus () {
	fields.resize ((int)EStatusField::COUNT);
}

string AlertStatus::get (EStatusField key) const {
	return fields [(int)key];
}

bool AlertStatus::set (EStatusField key, const string & value) {
	const bool changed = value != fields [(int)key];
	fields [(int)key] = value;
	
	return changed;
}

bool AlertStatus::set (EStatusField key, const char * value) {
	return set (key, string (value));
}

bool AlertStatus::set (EStatusField key, const QByteArray & value) {
	return set (key, value.toStdString ());
}

bool AlertStatus::set (EStatusField key, const QString & value) {
	return set (key, value.toUtf8 ());
}

bool AlertStatus::set (EStatusField key, bool value) {
	if (value) {
		return set (key, string ("true"));
	}
	else {
		return set (key, string ("false"));
	}
}

bool AlertStatus::set (EStatusField key, int64_t value) {
	return set (key, to_string (value));
}

bool AlertStatus::set (EStatusField key, int32_t value) {
	return set (key, to_string (value));
}

FullState AlertStatus::to_state_map () const {
	FullState result;
	
	// This must be in the same order as EStatusField, with COUNT missing
	
	const auto names = get_status_field_names ();
	
	for (uint32_t i = 0; i < names.size (); i++) {
		result [names [i]] = fields [i];
	}
	
	return result;
}

AlertStatus AlertStatus::from_state_map (const FullState & state) {
	AlertStatus result;
	
	const auto names = get_status_field_names ();
	
	for (uint32_t i = 0; i < names.size (); i++) {
		result.fields [i] = state.at (names [i]);
	}
	
	return result;
}

// Update things that are even less critical

void AlertStatus::update_hourly_system_info (const SystemInfo & info) 
{
	set (EStatusField::KernelUptime, info.kernel_uptime_s);
	set (EStatusField::InternalDiskFree, info.internal_disk_free_b);
	set (EStatusField::SdCardFree, info.sd_card_free_b);
	set (EStatusField::SdCardId, info.sd_card_id);
	set (EStatusField::AlertWatchVmRss, info.alert_watch_vm_rss);
	set (EStatusField::VirtuAlertVmRss, info.virtu_alert_vm_rss);	
}

Logger::Logger (const QString & f):
	filename (f)
{
	write_line ("");
	write_line ("    Logger created.");
}

QString current_date_time_utc () {
	return QDateTime::currentDateTimeUtc ().toString (Qt::ISODate);
}

void Logger::write_line_q (const QString & s) const {
	write_line_b ((current_date_time_utc () + " " + s + "\n").toUtf8 ());
}

void Logger::write_line (const string & s) const {
	write_line_b (current_date_time_utc ().toUtf8 () + QByteArray::fromStdString (" " + s + "\n"));
}

void Logger::write_line_b (const QByteArray & l) const {
	// 2 MiB
	const int64_t size_limit = 2 * 1024 * 1024;
	
	// The main log doesn't get many writes, so I'll check for rotation
	// every time. If this was the delta logs, I would only do it every hour,
	// since there's no point checking every 2 seconds.
	
	QFile f (filename);
	
	if (f.size () >= size_limit) {
		QFile::remove (filename + ".5");
		QFile::rename (filename + ".4", filename + ".5");
		QFile::rename (filename + ".3", filename + ".4");
		QFile::rename (filename + ".2", filename + ".3");
		QFile::rename (filename + ".1", filename + ".2");
		QFile::rename (filename, filename + ".1");
	}
	
	// Re-open the file on every line, so that `Logger` can stay const.
	
	f.open (QFile::WriteOnly | QFile::Append);
	
	f.write (l);
}

DayLogger::DayLogger (const QString & p, const std::string & s, const DayLoggerLevel l):
	path (p),
	file_suffix (s),
	log_level (l)
{}

DeltaLogLine DayLogger::format (const string & line, const QDateTime & now) const
{
	const auto current_month_dir = path + "/" + now.toString ("yyyy_MM");
	const auto today_string = now.toString ("yyyy_MM_dd_Z").toUtf8 ().toStdString () + file_suffix;
	
	return DeltaLogLine {
		current_month_dir.toUtf8 ().toStdString (),
		today_string,
		line,
	};
}

DeltaLogLine DayLogger::format (const string & line) const {
	const auto now = QDateTime::currentDateTimeUtc ();
	
	return format (now.toString (Qt::ISODate).toUtf8 ().toStdString () + " " + line, now);
}

void DayLogger::line (IoThread & io_thread, const std::string & s) const {
	if (log_level < LOG_DEBUG) {
		return;
	}
	if (path == "") {
		// Do not log anything if the path is empty
		// Usually, we should set the path when initializing a logger, 
		// this is used for usb_logger as it should not log to any random place when there are no usb-updater connection
		return;
	}
	io_thread.enqueue_delta_line (std::move (format (s)));
}

void DayLogger::line (IoThread & io_thread, const std::string & s) {
	if (log_level < LOG_DEBUG) {
		return;
	}
	if (last_logged_line == s || s.empty()) {
		return;
	}
	io_thread.enqueue_delta_line (std::move (format (s)));
	last_logged_line = s;
}

DeltaLogger::DeltaLogger (const QString & p):
	inner (p, "_alert_watch_log.txt"),
	last_hour (""),
	filter ()
{}

DeltaLogLine DeltaLogger::state_to_line (const AlertStatus & status, const QDateTime & now) 
{
	ZoneScoped;
	
	const auto current_hour_string = now.toString ("yyyy_MM_dd HH");
	
	if (last_hour != current_hour_string) {
		// Reset the delta encoder every hour just to be safe. We can weaken this later.
		// This must happen at least as often as we open a new file.
		
		filter.reset ();
		last_hour = current_hour_string;
	}
	
	const FullState full_state = status.to_state_map ();
	const DeltaState delta_state = filter.encode_delta (full_state);
	
	return inner.format (DeltaFilter::state_to_csv (delta_state), now);
}

PrometheusLogger::PrometheusLogger (const QString & p):
	path (p),
	last_hour (""),
	seen_metric_names ()
{}

DeltaLogLine PrometheusLogger::counter (
	const string & metric_name, 
	const string & help, 
	double x
) {
	return write_line (metric_name, "counter", help, x);
}

DeltaLogLine PrometheusLogger::gauge (
	const string & metric_name, 
	const string & help, 
	double x
) {
	return write_line (metric_name, "gauge", help, x);
}

DeltaLogLine PrometheusLogger::write_line (
	const string & metric_name, 
	const string & type,
	const string & help,
	double x
) {
	const auto now = QDateTime::currentDateTimeUtc ();
	const auto current_hour_string = now.toString ("yyyy_MM_dd HH");
	
	if (last_hour != current_hour_string) {
		seen_metric_names.clear ();
		last_hour = current_hour_string;
	}
	
	const auto current_month_dir = path + "/" + now.toString ("yyyy_MM");
	const auto today_string = now.toString ("yyyy_MM_dd_Z").toUtf8 ().toStdString () + "_alert_watch_metrics.txt";
	
	stringstream line;
	
	if (seen_metric_names.find (metric_name) == seen_metric_names.end ()) {
		line << "# HELP " << metric_name << ' ' << help << '\n';
		line << "# TYPE " << metric_name << ' ' << type << '\n';
		
		seen_metric_names.insert (metric_name);
	}
	
	line << metric_name << ' ' << x;
	
	return DeltaLogLine {
		current_month_dir.toUtf8 ().toStdString (),
		today_string,
		line.str (),
	};
}

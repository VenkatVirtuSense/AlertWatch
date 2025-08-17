#pragma once

#include <string>
#include <unordered_set>

#include <QDateTime>
#include <QSet>
#include <QString>
#include <QVector>

#include "delta-filter.h"
#include "delta-log-line.h"
#include "histogram.h"
#include "io-thread.h"

struct SystemInfo;
struct WatchdogConfig;

// This also includes some data that VirtuAlert sends to us through
// the heartbeat. If VirtuAlert isn't running, that data is either 
// blank or stale. Either way, the delta filter will hide it.

// This maps 1:1 with get_status_field_names in logger.cpp.
// If you change one, change the other.

// Cookie 4WGFOXZU

enum class EStatusField {
	//     AlertWatch gets these directly:
	
	//   Can't change during an AlertWatch instance
	
	VersionFolder = 0,
	ExpectedVersion,
	AlertWatchSerialNumber,
	MachineId,
	InstanceId,
	
	// Should not change
	
	KinectStartup,
	KinectRuntime,
	
	// Not likely to change
	
	AstraBad,
	
	// Can change whenever something is fixed or broken
	
	ErrorCode,
	
	//   Changes a few times a day or week:
	//   (Unless the WiFi is really bad)
	
	// By the time I get to the logger, the actual on/off command has been
	// parsed and turned into a boolean. If the command is anything unexpected,
	// I ignore it and keep the previous command. So this isn't the literal
	// command from the server, but it's true or false depending on the last
	// valid "on" or "off" I received.
	ServerWantsAlertOn,
	ServerWantsVideoCall,
	AlertIsOn,
	CallIsOn,
	RiskLevel,
	ViolentType,
	IrReceiver,
	DecisionDebug,
	
	// From the notifications endpoint, not the config or update endpoints
	AlertWatchLastCurlCode,
	AlertWatchLastHttpCode,
	NotificationsServerIp,
	
	UpdateLastHttpCode,
	
	WifiIpAddress,
	WifiMacAddress,
	
	EthernetIpAddress,
	EthernetMacAddress,
	
	// Hourly stuff
	
	SystemOnTime,
	
	// Needed for a feedback loop for cloud config
	
	CloudConfigLastApplied,
	CloudConfigLastReceived,
	
	// Both bytes
	InternalDiskFree,
	SdCardFree,
	SdCardId,
	
	// String from the /proc/whatever/status file
	AlertWatchVmRss,
	VirtuAlertVmRss,
	
	// Subprocess stuff
	
	PtthIsOn,
	DropbearIsOn,
	LastSensorResetSucceeded,
	
	// Updater subprocess stuff
	
	UpdaterStatus,
	UpdaterBytesDownloaded,
	UpdaterBytesPerSecond,
	UpdaterRunCount,
	
	//   Constantly changing:
	
	AlertWatchMonotonicTime, // milliseconds
	AlertWatchUtcTime,
	KernelUptime,
	
	//     VirtuAlert sends these through its heartbeat, if it's running:
	
	//   These can't change during a VirtuAlert instance
	
	VirtuAlertSerialNumber,
	
	//   These can change a few times a day or week, if the WiFi is bad
	
	VirtuAlertLastCurlCode,
	VirtuAlertLastHttpCode,
	
	//   Changes a few times a day
	
	PauseState,
	MonitoringCalibrationState,
	MonitoringMode,
	ViewStatus,
	LastStateChangeTime, // Uses AlertWatchMonotonicTime
	
	//   Constantly changing:
	
	FramesProcessed,
	VirtuAlertEpochTime,
	VirtuAlertCalendarTime,
	
	//     Unused, this is a common trick in C / C++ to count enum length
	COUNT,
};

std::vector <std::string> get_status_field_names ();

struct AlertStatus {
	// Fields are keyed by EStatusField
	QVector <std::string> fields;
	
	AlertStatus ();
	
	std::string get (EStatusField key) const;
	
	bool set (EStatusField key, const std::string & value);
	bool set (EStatusField key, const char * value);
	bool set (EStatusField key, const QByteArray & value);
	bool set (EStatusField key, const QString & value);
	bool set (EStatusField key, int64_t value);
	bool set (EStatusField key, int32_t value);
	bool set (EStatusField key, bool value);
	
	FullState to_state_map () const;
	AlertStatus from_state_map (const FullState & state);
	
	void update_hourly_system_info (const SystemInfo & info);
};

// Counters and stuff that help the server understand what happens in
// between 30-second report intervals, but which are redundant with 
// the delta logs.

struct DerivedMetrics {
	// One of these gets incremented every 2 seconds
	
	uint64_t aw_online_count = 0;
	uint64_t aw_offline_count = 0;
	
	// Same as above
	
	uint64_t va_online_count = 0;
	uint64_t va_offline_count = 0;
	
	// Subprocess launch
	
	uint64_t va_launch_count = 0;
	uint64_t sensor_reset_count = 0;
	uint64_t ptth_launch_count = 0;
	uint64_t dropbear_launch_count = 0;
	uint64_t updater_launch_count = 0;
	
	// Milliseconds
	MetricHistogram heartbeat_histo;
};

struct Logger {
	QString filename;
	
	Logger (const QString & filename);
	
	// I want to slowly phase out Qt, especially QString.
	// I don't like it anymore, I don't see it being future-proof,
	// most of all because it's UTF-16 and not UTF-8.
	
	void write_line_q (const QString & line) const;
	void write_line (const std::string & line) const;
	
private:
	// Declaring private functions in headers is one of my least favorite
	// C++ idioms. It makes no sense.
	
	void write_line_b (const QByteArray &) const;
};

// A logger that splits its files by calendar date

enum DayLoggerLevel {
	LOG_NONE = 0,
	LOG_ERROR = 1,
	LOG_WARNING = 2,
	LOG_INFO = 3,
	LOG_DEBUG = 4
};
struct DayLogger {
	QString path;
	std::string file_suffix;
	std::string last_logged_line;
	DayLoggerLevel log_level;
	
	DayLogger (const QString & path, const std::string & file_suffix, const DayLoggerLevel log_level = LOG_DEBUG);
	
	// Format a line
	DeltaLogLine format (const std::string & line, const QDateTime & now) const;
	
	// Format a line
	DeltaLogLine format (const std::string & line) const;

	// Reset logger path
	void reset_path(const QString new_path) {
		path = new_path;
	}
	
	// Both line member functions are default to LOG_DEBUG level
	// TODO: add other log level functions

	// Enqueue the line onto the I/O thread
	void line (IoThread & io_thread, const std::string & line) const;

	// Overload a non-const version of line function 
	// 1. only used by non-const DayLogger instance
	// 2. prevent continuous duplicate logs spam by compare new input log line with last_logged_line 
	void line (IoThread & io_thread, const std::string & line);
};

// An improved logger that splits its files by calendar date
// and uses the DeltaFilter class to make them smaller.
// The current time is also injected to make testing simpler,
// or if we believe we know the date better than Linux does. (Which can happen)

struct DeltaLogger {
	DayLogger inner;
	QString last_hour;
	
	DeltaFilter filter;
	
	DeltaLogger (const QString & path);
	
	// Note that 'now' could be different from the calendar times in
	// 'status'. It can't be helped.
	
	DeltaLogLine state_to_line (const AlertStatus & status, const QDateTime & now);
};

// A logger that prints logs in a sort-of Prometheus format
// The original logger isn't that great because it never deletes old log lines.
// The delta logger isn't that great because it produces very long log lines
// that are in a bad almost-CSV format.

struct PrometheusLogger {
	QString path;
	QString last_hour;
	
	std::unordered_set <std::string> seen_metric_names;
	
	PrometheusLogger (const QString & path);
	
	DeltaLogLine counter (const std::string & metric_name, const std::string & help, double x);
	DeltaLogLine gauge (const std::string & metric_name, const std::string & help, double x);
	
private:
	DeltaLogLine write_line (const std::string & metric_name, const std::string & type, const std::string & help, double x);
};

#pragma once

#include <stdint.h>
#include <string>
#include <vector>

namespace PersistentMetrics {

using namespace std;

enum class StartReason {
	PowerOn,
	Relaunched,
	Manual,
	UpdatedFromOldVersion,
};

enum class StopReason {
	AutoRebootLostNetwork,
	AutoRebootLostSensor,
	FailedToAutoReboot,
	RemoteReboot,
	SelfUpdate,
	LightDisconnected,
	SDReadOnly,
	Unknown,
};

enum class Event {
	AlertWatchHangAlertRunning,
	AlertWatchHangAlertNotRunning,
	SensorResetFailed,
	VirtuAlertRestart,
};

struct Counter {
	string key;
	int64_t value;
};

struct Metrics {
	vector <Counter> counters;
};

Metrics count_start_reason (StartReason);
void count_stop_reason (StopReason);
Metrics count_event (Event);

void set_ntp_epoch_time ();

// Everything is in milliseconds.

int64_t aw_ontime_read (const string & instance_id, int64_t instance_uptime_ms);
void aw_ontime_write (const string & instance_id, int64_t instance_uptime_ms);

int64_t get_key_count_from_db (const string &);
string stop_reason_str (StopReason);
void reset_counter (const string &);
}

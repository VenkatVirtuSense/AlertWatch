#include "persistent-metrics.h"

#include <chrono>
#include <iostream>
#include <string>

#include <QDateTime>
#include <QDir>

#include "sqlite3/sqlite3.h"
#include "Tracy.hpp"

#include "database.h"

namespace PersistentMetrics {

using namespace std;
using namespace std::chrono;

using namespace SqliteWrapper;

int migrate_to_1 (sqlite3 * db) {
	exec (db, "create table aw_counters (key text primary key not null, value integer not null);");
	
	// You cannot use sqlite3_bind_int with pragmas. It's pretty baffling.
	exec (db, "pragma user_version = 1;");
	
	return 0;
}

int migrate_to_2 (sqlite3 * db) {
	exec (db, "create table on_time (key text primary key not null, cumulative_ms integer not null, instance_id text not null, instance_uptime_ms integer not null, start_epoch integer, start_rfc3339 text);");
	
	exec (db, "pragma user_version = 2;");
	
	return 0;
}

int migrate_to_3 (sqlite3 * db) {
	exec (db, "create table failed_reboot_metrics (shutting_down_epoch_s integer, metric_start_epoch_s integer, metric_start_system_on_ms integer, pass integer not null, fail integer not null);");
	exec (db, "insert into failed_reboot_metrics (shutting_down_epoch_s, metric_start_epoch_s, metric_start_system_on_ms, pass, fail) values (null, null, null, 0, 0);");
	
	exec (db, "pragma user_version = 3;");
	
	return 0;
}

int get_user_version (sqlite3 * db) {
	Statement get_version (db, "pragma user_version;");
	
	auto rc = sqlite3_step (*get_version);
	if (rc != SQLITE_ROW) {
		cerr << "Couldn't get DB user version: " << rc << endl;
		TracyMessageL ("No user_version");
		return 1;
	}
	
	return sqlite3_column_int (*get_version, 0);
}

int migrate (sqlite3 * db, int version_before, int version_after, int (*callback)(sqlite3 *)) {
	if (db == nullptr) {
		TracyMessageL ("No database");
		return 1;
	}
	
	const auto user_version = get_user_version (db);
	
	if (user_version != version_before) {
		return 0;
	}
	
	if (exec (db, "begin;") != SQLITE_OK) {
		return 0;
	}
	
	if (callback (db) != 0) {
		TracyMessageL ("Error in migration callback");
		return 1;
	}
	
	if (exec (db, "commit;") != SQLITE_OK) {
		cerr << "Couldn't commit DB version to '" << version_after << "'" << endl;
		TracyMessageL ("sqlite3_step");
		return 1;
	}
	
	return 0;
}

Database open_metrics_db () {
	ZoneScoped;
	
	QDir ().mkpath ("alert_watch_persistent");
	
	Database db ("alert_watch_persistent/metrics.sqlite");
	if (*db == nullptr) {
		TracyMessageL ("Couldn't open DB");
		return db;
	}
	
	migrate (*db, 0, 1, migrate_to_1);
	migrate (*db, 1, 2, migrate_to_2);
	// migrate (*db, 2, 3, migrate_to_3);
	
	if (get_user_version (*db) != 2) {
		cerr << "Couldn't complete all DB migrations." << endl;
		TracyMessageL ("Migration failed");
		db.close ();
	}
	
	return db;
}

void incr_counter (sqlite3 * db, const string & key) {
	Statement s (db, "insert into aw_counters (key, value) values (?1, 1) on conflict (key) do update set value = value + 1;");
	
	sqlite3_bind_text (*s, 1, key.c_str (), key.size (), SQLITE_TRANSIENT);
	sqlite3_step (*s);
}

void incr_counter (const string & key) {
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return;
	}
	
	incr_counter (*db, key);
}

void set_counter (sqlite3 * db, const string & key, int64_t value) {
	Statement s (db, "insert or replace into aw_counters (key, value) values (?1, ?2);");
	
	sqlite3_bind_text (*s, 1, key.c_str (), key.size (), SQLITE_TRANSIENT);
	sqlite3_bind_int64 (*s, 2, value);
	sqlite3_step (*s);
}


void reset_counter (const string & key) {
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return;
	}
	Statement s (*db, "insert or replace into aw_counters (key, value) values (?1, ?2);");
	
	sqlite3_bind_text (*s, 1, key.c_str (), key.size (), SQLITE_TRANSIENT);
	sqlite3_bind_int64 (*s, 2, 0);
	sqlite3_step (*s);
}

void set_ntp_epoch_time () {
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return;
	}
	
	const int64_t last_ntp_epoch_s = duration_cast <seconds> (system_clock::now ().time_since_epoch ()).count ();
	
	set_counter (*db, "last_ntp_epoch_s", last_ntp_epoch_s);
}

string start_reason_str (StartReason r) {
	switch (r) {
		case StartReason::PowerOn:
			return "start_power_on";
		case StartReason::Relaunched:
			return "start_relaunched";
		case StartReason::Manual:
			return "start_manual";
		case StartReason::UpdatedFromOldVersion:
			return "start_updated_from_old_version";
		default:
			return "start_unknown";
	}
}

Metrics read_metrics (sqlite3 * db) {
	Metrics m;
	
	Statement s (db, "select key, value from aw_counters;");
	
	while (sqlite3_step (*s) == SQLITE_ROW) {
		Counter c;
		
		c.key = (const char *)sqlite3_column_text (*s, 0);
		c.value = sqlite3_column_int64 (*s, 1);
		
		m.counters.push_back (c);
	}
	
	return m;
}

int64_t read_metric_given_key (sqlite3 * db, const string & query_key) {
	
	Counter c; c.key = "none", c.value = 0;
	Statement s (db, "select key, value from aw_counters;");
	
	while (sqlite3_step (*s) == SQLITE_ROW) {
		const auto key_table = (const char *)sqlite3_column_text (*s, 0);
		if (query_key == key_table)	 {
			c.key = query_key;
			c.value = sqlite3_column_int64 (*s, 1);
		}
	}
	return c.value;
}

Metrics count_start_reason (StartReason r) {
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return Metrics ();
	}
	
	const auto key (start_reason_str (r));
	
	// aw_ontime_read
	
	// begin
	// select strftime ('%s') - shutting_down_epoch_s, metric_start_epoch_s from failed_reboot_metrics;
	// update failed_reboot_metrics set (metric_start_epoch_s, metric_start_system_on_ms) = (?1, ?2);
	// update failed_reboot_metrics set (pass, shutting_down_epoch_s) = (pass + 1, null);
	// select pass, fail from failed_reboot_metrics;
	// commit
	
	incr_counter (*db, key);
	return read_metrics (*db);
}

string stop_reason_str (StopReason reason) {
	switch (reason) {
		case StopReason::AutoRebootLostNetwork:
			return "stop_automatic_power_cycle";
		case StopReason::AutoRebootLostSensor:
			return "stop_auto_reboot_lost_sensor";
		case StopReason::FailedToAutoReboot:
			return "stop_failed_to_auto_reboot";
		case StopReason::RemoteReboot:
			return "stop_remote_reboot";
		case StopReason::SelfUpdate:
			return "stop_self_update";
		case StopReason::LightDisconnected:
			return "stop_light_disconnected";
		default:
			return "stop_unknown";
	}
}

void count_stop_reason (StopReason r) {
	const auto key (stop_reason_str (r));
	incr_counter (key);
	
	const int64_t shutting_down_epoch = duration_cast <seconds> (system_clock::now ().time_since_epoch ()).count ();
	
	// update failed_reboot_metrics set shutting_down_epoch_s = strftime ('%s');
}

string event_str (Event e) {
	switch (e) {
		case Event::AlertWatchHangAlertRunning:
			return "aw_hang_alert_running";
		case Event::AlertWatchHangAlertNotRunning:
			return "aw_hang_alert_not_running";
		case Event::SensorResetFailed:
			return "sensor_reset_failed";
		case Event::VirtuAlertRestart:
			return "va_restart";
		default:
			return "unknown";
	}
}

Metrics count_event (Event e) {
	const auto key (event_str (e));
	
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return Metrics ();
	}
	
	incr_counter (*db, key);
	return read_metrics (*db);
}

int64_t get_key_count_from_db (const string & key_str) {
	const auto key (key_str);
	
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return -1;
	}

	return read_metric_given_key (*db, key_str);
}

int64_t aw_ontime_read (const string & instance_id, int64_t instance_uptime)
{
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return -1;
	}
	
	Statement s (*db, "select cumulative_ms, instance_id, instance_uptime_ms from on_time where key = 'AlertWatch';");
	
	if (sqlite3_step (*s) != SQLITE_ROW) {
		// cout << "No rows in `on_time` table" << endl;
		return instance_uptime;
	}
	
	const int64_t cumulative_ms = sqlite3_column_int64 (*s, 0);
	const string last_instance_id = (const char *)sqlite3_column_text (*s, 1);
	const int64_t last_uptime_ms = sqlite3_column_int64 (*s, 2);
	
	if (last_instance_id == instance_id) {
		// Our instance is already written in the DB
		return cumulative_ms + instance_uptime;
	}
	else {
		// Our instance hasn't been accumulated yet
		return cumulative_ms + last_uptime_ms + instance_uptime;
	}
}

void aw_ontime_write (const string & instance_id, int64_t instance_uptime_ms)
{
	auto db = open_metrics_db ();
	if (*db == nullptr) {
		return;
	}
	
	if (exec (*db, "begin;") != SQLITE_OK) {
		return;
	}
	
	// Initialize the row
	exec (*db, "insert or abort into on_time (key, cumulative_ms, instance_id, instance_uptime_ms, start_epoch) values ('AlertWatch', 0, '', 0, 0);");
	
	Statement s (*db, "select cumulative_ms, instance_id, instance_uptime_ms from on_time where key = 'AlertWatch'");
	
	if (sqlite3_step (*s) != SQLITE_ROW) {
		cout << "Impossible error - AlertWatch on-time row not initialized" << endl;
		return;
	}
	
	const int64_t cumulative_ms = sqlite3_column_int64 (*s, 0);
	const string last_instance_id = (const char *)sqlite3_column_text (*s, 1);
	const int64_t last_uptime_ms = sqlite3_column_int64 (*s, 2);
	
	if (last_instance_id != instance_id) {
		Statement s (*db, "update on_time set (cumulative_ms, instance_id, instance_uptime_ms) = (?1, ?2, ?3) where key = 'AlertWatch';");
		
		sqlite3_bind_int64 (*s, 1, cumulative_ms + last_uptime_ms);
		sqlite3_bind_text (*s, 2, instance_id.c_str (), instance_id.size (), SQLITE_TRANSIENT);
		sqlite3_bind_int64 (*s, 3, 0);
		sqlite3_step (*s);
		
		// cout << "Integrated on-time from last instance" << endl;
	}
	
	{
		Statement s (*db, "update on_time set (instance_id, instance_uptime_ms) = (?1, ?2) where key = 'AlertWatch';");
		
		sqlite3_bind_text (*s, 1, instance_id.c_str (), instance_id.size (), SQLITE_TRANSIENT);
		sqlite3_bind_int64 (*s, 2, instance_uptime_ms);
		sqlite3_step (*s);
	}
	
	int64_t start_epoch_s = 0;
	int64_t now_epoch_s = 0;
	
	{
		Statement s (*db, "select start_epoch, strftime ('%s', 'now') from on_time where key = 'AlertWatch'");
		
		sqlite3_step (*s);
		start_epoch_s = sqlite3_column_int64 (*s, 0);
		now_epoch_s = sqlite3_column_int64 (*s, 1);
	}
	
	if (start_epoch_s == 0 && now_epoch_s >= 1625262663) {
		Statement s (*db, "update on_time set (start_epoch) = (?1) where key = 'AlertWatch';");
		
		sqlite3_bind_int64 (*s, 1, now_epoch_s);
		sqlite3_step (*s);
		
		cout << "Set start_epoch" << endl;
	}
	
	if (exec (*db, "commit;") != SQLITE_OK) {
		return;
	}
	
	// cout << "Wrote on-time" << endl;
}

}

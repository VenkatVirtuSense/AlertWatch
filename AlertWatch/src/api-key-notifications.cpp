#include "api-key-notifications.h"

#include <chrono>
#include <iostream>

#include <QDir>
#include <QFile>
#include <QMessageAuthenticationCode>
#include <QTextStream>

#include "sqlite3/sqlite3.h"

#include "database.h"

using namespace std;

using namespace SqliteWrapper;

ApiKeyNotifications::ApiKeyNotifications (const ApiKeyNotificationsSettings & c):
	config (c),
	db (nullptr),
	opened (false)
{
	QFile f ("api-key.txt");
	
	if (f.open (QFile::ReadOnly)) {
		QTextStream in(&f);
		old_main_server_key = in.readLine().trimmed().toUtf8();
		old_healthcheck_endpoint_key = in.readLine().trimmed().toUtf8();
	}
	else {
		cerr << "Couldn't open api-key.txt" << endl;
	}

	if (old_main_server_key.isEmpty()) {
		old_main_server_key = "5e69b181-c439-4a45-9fd0-4450afe1543d";
	}
	if (old_healthcheck_endpoint_key.isEmpty()) {
		old_healthcheck_endpoint_key = "ce7617b2-fc66-461f-b428-657cbca7ac30";
	}
}

void ApiKeyNotifications::open (QByteArray machine_id) 
{
	if (opened) {
		return;
	}
	
	// I didn't want to end up with 2 databases but the other is called
	// persistent-metrics.sqlite so it wouldn't make sense to keep
	// API keys in there. Also I think this should be in internal memory.
	
	QDir ().mkpath ("alert_watch_persistent");
	
	// TODO: Next time you touch this, make it use a wrapper that will
	// clean up the DB correctly. I think the old code might have a possible leak.
	
	if (sqlite3_open ("alert_watch_persistent/api-key-2.sqlite", &db) != SQLITE_OK)
	{
		cerr << "Couldn't open keys DB" << endl;
		close ();
		return;
	}
	
	Statement s (db, "pragma user_version;");
	
	auto rc = sqlite3_step (*s);
	if (rc != SQLITE_ROW) {
		cerr << "Couldn't get DB user version: " << rc << endl;
		close ();
		return;
	}
	
	auto user_version = sqlite3_column_int (*s, 0);
	
	// Generate molly-guard using an HMAC that's really weak, just to protect
	// against accidents
	// I could do this for individual keys, but that's too much
	
	QMessageAuthenticationCode hmac (QCryptographicHash::Sha256);
	hmac.setKey ("FBDZT7UHV23IAKYC");
	hmac.addData (machine_id);
	const auto hmac_hex_expected = hmac.result ().toHex ();
	
	// DB migration
	
	if (user_version == 0) {
		exec (db, "begin;");
		
		exec (db, "create table sensor_kv (key text primary key not null, value text not null);");
		exec (db, "create table keys_notification_server_keys (url text primary key not null, key text not null, time_created integer not null);");
		exec (db, "pragma user_version = 1;");
		
		{
			Statement s (db, "insert into sensor_kv (key, value) values ('machine_id', ?1)");
			
			s.bind_text (1, machine_id);
			sqlite3_step (*s);
		}
		
		{
			Statement s (db, "insert into sensor_kv (key, value) values ('molly_guard', ?1)");
			
			s.bind_text (1, hmac_hex_expected);
			sqlite3_step (*s);
		}
		
		if (exec (db, "commit;") != SQLITE_OK) {
			cerr << "Couldn't migrate DB" << endl;
			close ();
			return;
		}
	}
	
	// Check molly-guard
	
	{
		Statement s (db, "select value from sensor_kv where key = 'molly_guard';");
		sqlite3_step (*s);
		
		const auto hmac_hex_actual = s.column_bytearray (0);
		
		if (hmac_hex_actual != hmac_hex_expected) {
			throw logic_error ("Molly-guard for API keys doesn't match. Was api-key-2.sqlite copied from another sensor?");
		}
	}
	
	opened = true;
}

void ApiKeyNotifications::close () {
	opened = false;
	sqlite3_close (db);
	db = nullptr;
}

ApiKeyNotifications::~ApiKeyNotifications () {
	close ();
}

bool ApiKeyNotifications::db_is_open () const {
	return opened;
}

QByteArray ApiKeyNotifications::get_key (const QByteArray & endpoint_url) const 
{
	if (! db_is_open ()) {
		return old_main_server_key;
	}
	
	const auto start_time = chrono::steady_clock::now ();
	
	QByteArray key = old_main_server_key;
	
	Statement s (db, "select key from keys_notification_server_keys where url = ?1;");
	
	s.bind_text (1, endpoint_url);
	if (sqlite3_step (*s) == SQLITE_ROW) {
		key = s.column_bytearray (0);
	}
	
	const auto end_time = chrono::steady_clock::now ();
	const auto dur = end_time - start_time;
	const int64_t dur_us = chrono::duration_cast <chrono::microseconds> (dur).count ();
	
	if (config.show_debug) {
		cerr << "Read key from DB in " << dur_us << " us" << endl;
	}
	
	return key;
}

void ApiKeyNotifications::save_key (const QByteArray & endpoint_url, const string & key)
{
	if (! db_is_open ()) {
		return;
	}
	
	const auto start_time = chrono::steady_clock::now ();
	
	Statement s (db, "insert into keys_notification_server_keys (url, key, time_created) values (?1, ?2, strftime ('%s')) on conflict (url) do update set key = ?2, time_created = strftime ('%s');");
	
	s.bind_text (1, endpoint_url);
	s.bind_text (2, key);
	
	auto rc = sqlite3_step (*s);
	if (rc != SQLITE_DONE) {
		if (config.show_debug) {
			cerr << "Error saving key: " << rc << endl;
			cerr << sqlite3_errmsg (db) << endl;
		}
	}
	
	const auto end_time = chrono::steady_clock::now ();
	const auto dur = end_time - start_time;
	const int64_t dur_us = chrono::duration_cast <chrono::microseconds> (dur).count ();
	
	if (config.show_debug) {
		cerr << "Saved key to DB in " << dur_us << " us" << endl;
	}
}

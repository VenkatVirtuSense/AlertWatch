#pragma once

#include <string>

#include <QByteArray>
#include <QHash>

#include "api-key-notifications-settings.h"

struct sqlite3;

class ApiKeyNotifications {
public:
	explicit ApiKeyNotifications (const ApiKeyNotificationsSettings &);
	~ApiKeyNotifications ();
	
	void open (QByteArray machine_id);
	void close ();
	bool db_is_open () const;
	
	ApiKeyNotifications (const ApiKeyNotifications & o) = delete;
	ApiKeyNotifications (const ApiKeyNotifications && o) = delete;
	const ApiKeyNotifications & operator = (const ApiKeyNotifications & o) = delete;
	const ApiKeyNotifications & operator = (const ApiKeyNotifications && o) = delete;
	
	QByteArray get_key (const QByteArray & endpoint_url) const;
	void save_key (const QByteArray & endpoint_url, const std::string & key);

	QByteArray get_key_main () const {
		return old_main_server_key;
	}
	QByteArray get_key_healthcheck () const {
		return old_healthcheck_endpoint_key;
	}
	
private:
	const ApiKeyNotificationsSettings & config;
	
	sqlite3 * db;
	bool opened;
	
	// Shared fixed keys
	QByteArray old_main_server_key;
	QByteArray old_healthcheck_endpoint_key;
};

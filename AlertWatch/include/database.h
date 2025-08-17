#pragma once

// Convenience functions / classes for using SQLite from C++

#include <string>
#include <unordered_map>

#include <QByteArray>

#include "sqlite3/sqlite3.h"

using namespace std;

namespace SqliteWrapper {

using namespace std;

// RAII wrappers

struct Statement {
	sqlite3_stmt * p;
	
	Statement (sqlite3 * db, const string & s);
	~Statement ();
	
	sqlite3_stmt * operator * ();
	
	Statement (const Statement & o) = delete;
	Statement (Statement && o) = delete;
	const Statement & operator = (const Statement & o) = delete;
	const Statement & operator = (Statement && o) = delete;
	
	int bind_text (int col, const QByteArray & val) const;
	int bind_text (int col, const string & val) const;
	
	QByteArray column_bytearray (int col) const;
};

struct Database {
	Database (const char * s);
	~Database ();
	
	void close ();
	
	sqlite3 * operator * ();
	const Database & operator = (Database && o);
	Database (Database && o);
	
	Database (const Database & o) = delete;
	const Database & operator = (const Database & o) = delete;
	
private:
	sqlite3 * p;
};

// sqlite3_exec

int exec (sqlite3 * db, const string & s);

}

enum class ERebootReason {
	Network_Loss,
	Sensor_Loss,
	Remote_Request,
	Notification_Light,
	SD_Read_Only,
	Unknown
};

class DataBase2 {
	const string db_path;
	const string create_tb_query;
protected:
	int execute_sql(const string& database, const string& sql, sqlite3_callback xCallback = nullptr, void* arg = nullptr);
public:
	DataBase2() {};
	DataBase2(const string path, const string query);
	string get_from_db(const string& query);
	void set_to_db(const string& query);
};

class RebootReasonMgr : DataBase2 {

	const string rebootDB;
	unordered_map<ERebootReason, string> rebootReasonMap;

	time_t last_reboot_time;
	ERebootReason last_reboot_reason;
	string last_reboot_reason_str;
	int last_reboot_fix; //0: not fix, 1: fix , 2: not set

	string read_reboot_reason();

public:

	RebootReasonMgr();

	string get_reason_str(ERebootReason enumReason) {return rebootReasonMap[enumReason];}
	void write_reboot_reason(ERebootReason enumReason);
	string get_reboot_info();
	void set_reboot_fix(ERebootReason eReason, bool fix);
};
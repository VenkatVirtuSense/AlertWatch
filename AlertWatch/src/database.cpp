#include <fstream>
#include <iostream>
#include <ctime>
#include <QByteArray>
#include <iomanip>
#include "database.h"
#include "Tracy.hpp"

namespace SqliteWrapper {

using namespace std;

Statement::Statement (sqlite3 * db, const string & s): 
	p (nullptr) 
{
	sqlite3_prepare_v2 (db, s.c_str (), s.size (), &p, nullptr);
}

Statement::~Statement () {
	sqlite3_finalize (p);
	p = nullptr;
}

sqlite3_stmt * Statement::operator * () {
	return p;
}

int Statement::bind_text (int col, const QByteArray & val) const
{
	return sqlite3_bind_text (p, col, val.constData (), val.size (), SQLITE_TRANSIENT);
}

int Statement::bind_text (int col, const string & val) const
{
	return sqlite3_bind_text (p, col, val.data (), val.size (), SQLITE_TRANSIENT);
}

QByteArray Statement::column_bytearray (int col) const
{
	const auto size = sqlite3_column_bytes (p, col);
	return QByteArray ((const char *)sqlite3_column_text (p, col), size);
}

int exec (sqlite3 * db, const string & s) {
	return sqlite3_exec (db, s.c_str (), nullptr, nullptr, nullptr);
}

Database::Database (const char * s): 
	p (nullptr) 
{
	sqlite3_open (s, &p);
	TracyMessageL ("DB open");
}

Database::Database (Database && o): p (nullptr) {
	p = o.p;
	o.p = nullptr;
}

Database::~Database () {
	close ();
}

void Database::close () {
	TracyMessageL ("DB close");
	sqlite3_close (p);
	p = nullptr;
}

sqlite3 * Database::operator * () {
	return p;
}

const Database & Database::operator = (Database && o) {
	close ();
	p = o.p;
	o.p = nullptr;
	return *this;
}

}

DataBase2::DataBase2(const string path, const string query) : db_path(path), create_tb_query(query) {
	// TODO: check if db_path exist
	execute_sql(db_path.c_str(), create_tb_query.c_str());
}

string DataBase2::get_from_db(const string& query) {
	string result;
	execute_sql(db_path.c_str(), query.c_str(), [](void *data, int argc, char **argv, char **azColName) {
		string* result = static_cast<string*>(data);
		if (argc > 0 && argv[0]) {
			*result = argv[0];
		}
		return 0;
	}, &result);
	return result;
}

void DataBase2::set_to_db(const string& query) {
	execute_sql(db_path.c_str(), query.c_str());
}

int DataBase2::execute_sql(const string& database, const string& sql, sqlite3_callback xCallback, void* arg) {
  sqlite3 *db;
  char *zErrMsg = 0;
  int rc;
  rc = sqlite3_open(database.c_str(), &db);
  if( rc ){
    fprintf(stderr, "Can't open database: %s\n", sqlite3_errmsg(db));
    sqlite3_close(db);
    return(1);
  }
  rc = sqlite3_exec(db, sql.c_str(), xCallback, arg, &zErrMsg);
  if( rc!=SQLITE_OK ){
    fprintf(stderr, "SQL error: %s\n", zErrMsg);
    sqlite3_free(zErrMsg);
  }
  sqlite3_close(db);
  return 0;
}

RebootReasonMgr::RebootReasonMgr()
	: rebootDB("alert_watch_persistent/metrics.sqlite"),
		rebootReasonMap({
			{ERebootReason::Network_Loss, "Have not seen notifications server for 5 minutes"},
			{ERebootReason::Sensor_Loss, "Sensor reset failed 10+ times consecutively"},
			{ERebootReason::Remote_Request, "Config server requested reboot"},
			{ERebootReason::Notification_Light, "Rebooting to fix notification light"},
			{ERebootReason::SD_Read_Only, "Rebooting to fix SD read-only"},
			{ERebootReason::Unknown, "Unknown"}
		}), last_reboot_time(0), last_reboot_reason(ERebootReason::Unknown), last_reboot_reason_str("Unknown"), last_reboot_fix(2) {
	execute_sql(rebootDB.c_str(), 
		"CREATE TABLE IF NOT EXISTS reboot(time INTEGER, reason INTEGER, reasonStr VARCHAR(255), fix BIT);");
	read_reboot_reason();
}

void RebootReasonMgr::write_reboot_reason(ERebootReason enumReason) {
	string sql = "INSERT INTO reboot(time, reason, reasonStr) VALUES(strftime('%s', 'now'), " + 
				to_string((int)enumReason) + ", '" + rebootReasonMap[enumReason] + "');";
	execute_sql(rebootDB.c_str(), sql.c_str());
}

string RebootReasonMgr::read_reboot_reason() {
	const string sql = "SELECT * FROM reboot ORDER BY time DESC LIMIT 1;";
	string ret;
	execute_sql(rebootDB.c_str(), sql.c_str(),
		[](void *mgrArg, int argc, char **argv, char **azColName) {
			RebootReasonMgr *mgr = (RebootReasonMgr*)mgrArg;
			for(int i=0; i<argc; i++){
				printf("%s = %s\n", azColName[i], argv[i] ? argv[i] : "NULL");
				if (argv[i] == nullptr)
					continue;
				string colName(azColName[i]);
				string value(argv[i]);
				if (colName == "time")
					mgr->last_reboot_time = stol(value);
				else if (colName == "reason")
					mgr->last_reboot_reason = (ERebootReason)stol(value);
				else if (colName == "reasonStr")
					mgr->last_reboot_reason_str = value;
				else if (colName == "fix") {
					if (value == "1")
						mgr->last_reboot_fix = true;
					else if (value == "0")
						mgr->last_reboot_fix = false;
					else {
						printf("fix value not set\n");
					}
				}
				else
					printf("Unknown column name\n");
			}
			printf("\n");
			return 0;
		}, this);
	return ret;
}

string RebootReasonMgr::get_reboot_info() {
	if (last_reboot_fix == 2) {
		return "N/A";
	}

	tm* tm = localtime(&last_reboot_time);
	ostringstream oss;
	oss << put_time(tm, "%Y-%m-%d %H:%M:%S: ");

	string ret(oss.str());
	ret += last_reboot_reason_str;
	
	//0: not fix, 1: fix , 2: not set
	if (last_reboot_fix == 1)
		ret += ", reboot fix the issue.";
	else if (last_reboot_fix == 0)
		ret +=", reboot doesn't fix the issue.";

	// Update database with reboot reason as `Unknown` and fix as `unset`
	write_reboot_reason(ERebootReason::Unknown);
	// Reset local variables
	last_reboot_fix = 2;

	return ret;
}

void RebootReasonMgr::set_reboot_fix(ERebootReason eReason, bool fix) {
	if ( eReason != last_reboot_reason ||
		time(nullptr) - last_reboot_time > 300)
		return;
	last_reboot_fix = fix;
	string sql = "UPDATE reboot SET fix = " + to_string(fix) + " WHERE time = (SELECT MAX(time) FROM reboot);";
	execute_sql(rebootDB.c_str(), sql.c_str());
}
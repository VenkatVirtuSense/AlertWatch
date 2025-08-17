#ifndef ALERT_WATCH_HEARTBEAT_H
#define ALERT_WATCH_HEARTBEAT_H

// I want to keep all the JSON-touching code in its own files as
// much as possible, since json.hpp is header-only and takes a long
// time to recompile on the Orbbec. So any .cpp file that does 
// #include "json.hpp" is going to compile really slow.

// This is only for the AlertWatch <---> server heartbeats.
// See "heartbeat-virtualert.h" for the VirtuAlert <---> AlertWatch heartbeat

#include <optional>
#include <QByteArray>
#include <QString>
#include <QVector>
#include <string>

#include "key-value-pair.h"

struct AlertStatus;
struct DerivedMetrics;
struct IoThreadMetrics;
class WatchdogConfig;

namespace PersistentMetrics {
	struct Metrics;
};

struct HeartbeatReply {
	bool valid;
	bool server_wants_alert_on;
	// We don't parse the risk level, because AlertWatch doesn't need to know it
	QString risk;
	QString room_no;
	std::optional <QString> Violent_Type;
	std::optional <QString> Expected_Alert_Version;
	std::optional <QString> Volume;
	std::optional <QString> Language;
	bool VitalWatchCommand;
	std::optional<bool> DisableRemote;

	// Empty string is treated as null
	QString Video_Conference_Url;
	
	QVector <KeyValuePair> Opaque;
	
	HeartbeatReply (const std::string & s);
};

#endif

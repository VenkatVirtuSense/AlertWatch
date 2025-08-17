#pragma once

#include <optional>
#include <stdint.h>

#include <QByteArray>
#include <QString>

// This file is for the VirtuAlert <---> AlertWatch heartbeat file

struct ParsedHeartbeatVirtuAlert {
	// Liveness metrics we can use to decide whether VirtuAlert
	// needs to be rebooted
	
	QString call_light_state;
	QString call_light_status;
	QString client_time;
	QString frames;
	QString no_bed_in_room;
	QString time;
	QString type_raw;
	QString virc_status;
	std::string frames_per_second;
	QString bluetooth_light_firmware;
	QString bluetooth_light_status;
	
	// Liveness metrics for stream_reader (calibration) or alert_generating
	// (monitoring) thread in VirtuAlert.
	
	ParsedHeartbeatVirtuAlert ();
	ParsedHeartbeatVirtuAlert (const QString & bytes);
	
	bool live_since (const ParsedHeartbeatVirtuAlert & other) const;
};

struct VaHeartbeatDelta {
	bool live;
	ParsedHeartbeatVirtuAlert old_hb;
	ParsedHeartbeatVirtuAlert new_hb;
};

struct VaHeartbeatState {
	int64_t get_heartbeat_time () const;
	const QByteArray & get_last_heartbeat () const;
	const VaHeartbeatDelta & get_parsed_heartbeats () const;
	std::optional <int64_t> get_launch_time () const;
	
	void alert_launched (int64_t current_time);
	VaHeartbeatDelta set_heartbeat (QByteArray new_heartbeat, int64_t current_time);
	
protected:
	std::optional <int64_t> launch_time;
	
	// This is only updated if we think the heartbeat is live.
	int64_t heartbeat_time = 0;
	
	QByteArray last_heartbeat;
	ParsedHeartbeatVirtuAlert last_parsed_heartbeat;

	VaHeartbeatDelta recent_parsed_heartbeats; // previous two last_parsed_heartbeat, including the most recent one
};

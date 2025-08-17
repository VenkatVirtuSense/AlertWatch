#include "heartbeat-virtualert.h"

#include <QDomDocument>

using namespace std;

ParsedHeartbeatVirtuAlert::ParsedHeartbeatVirtuAlert ()
{}

ParsedHeartbeatVirtuAlert::ParsedHeartbeatVirtuAlert (const QString & s):
	ParsedHeartbeatVirtuAlert ()
{
	// Copied, see cookie TRU7AZIK
	
	QDomDocument heartbeat_xml;
	heartbeat_xml.setContent (s);
	const auto attributes = heartbeat_xml.documentElement ().attributes ();
	
	for (int i = 0; i < attributes.count (); i++) {
		const auto attr = attributes.item (i).toAttr ();
		const auto name = attr.name ();
		const auto value = attr.value ();

		if (name == "call_light_state") {
			call_light_state = value;
		}
		else if (name == "call_light_status") {
			call_light_status = value;
		}
		else if (name == "client_time") {
			client_time = value;
		}
		else if (name == "frames") {
			frames = value;
		}
		else if (name == "no_bed_in_room") {
			no_bed_in_room = value;
		}
		else if (name == "time") {
			time = value;
		}
		else if (name == "type_raw") {
			type_raw = value;
		}
		else if (name == "virc_status") {
			virc_status = value;
		}
		else if (name == "frames_per_second") {
			frames_per_second = value.toStdString();
		}
		else if (name == "bluetooth_light_status") {
			bluetooth_light_status = value;
		}
		else if(name == "bluetooth_light_firmware") {
			bluetooth_light_firmware = value;
		}
	}
}

bool ParsedHeartbeatVirtuAlert::live_since (
	const ParsedHeartbeatVirtuAlert & other
) const {
	return 
		frames      != other.frames      ||
		client_time != other.client_time ||
		time        != other.time
	;
}

int64_t VaHeartbeatState::get_heartbeat_time () const {
	return heartbeat_time;
}

const QByteArray & VaHeartbeatState::get_last_heartbeat () const {
	return last_heartbeat;
}

const VaHeartbeatDelta & VaHeartbeatState::get_parsed_heartbeats () const {
	return recent_parsed_heartbeats;
}

optional <int64_t> VaHeartbeatState::get_launch_time () const {
	return launch_time;
}

void VaHeartbeatState::alert_launched (int64_t current_time) {
	launch_time = current_time;
	heartbeat_time = current_time;
}

VaHeartbeatDelta VaHeartbeatState::set_heartbeat (QByteArray ba, int64_t current_time) {
	const auto old_hb = last_parsed_heartbeat;
	
	const QString s = QString::fromUtf8 (ba);
	const ParsedHeartbeatVirtuAlert new_hb (s);
	const bool live = new_hb.live_since (old_hb);
	
	if (live) {
		// This time is for liveness, so only update if the HB is live.
		heartbeat_time = current_time;
	}
	
	// If the heartbeat doesn't seem to be live, don't do anything.
	// Eventually AlertWatch's 2-second tick will pick up that
	// VirtuAlert is frozen, and reboot it.
	
	// Whatever happens, update the "last" variables. There might be
	// non-liveness metrics we care about.
	
	last_heartbeat = ba;
	last_parsed_heartbeat = new_hb;

	recent_parsed_heartbeats = VaHeartbeatDelta {
		live,
		old_hb,
		new_hb,
	};
	
	return recent_parsed_heartbeats;
}

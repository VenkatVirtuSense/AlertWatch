#include "heartbeat.h"

// For debugging
#include <QCoreApplication>
#include <QDebug>
#include <QThread>

#include "base64.h"
#include "json.hpp"
#include "platform.h"
#include "utils.h"
#include "watchdog.h"

// This is for the heartbeat that goes from AlertWatch to the cloud servers

using json = nlohmann::json;
using string = std::string;
using std::nullopt;
using std::optional;

QByteArray Watchdog::make_heartbeat_json (
	const QByteArray & heartbeat_xml,
	const string & actual_version
) {
	const string xml (heartbeat_xml.constData (), heartbeat_xml.length ());
	string xml_b64;
	// This returns an error code but I assume it won't
	// TODO: Handle the error?
	Base64::Encode (xml, &xml_b64);
	
	json j = {
		{"Action", "heartbeat"},
		{"Params", {
			{"xmlstring", xml_b64},
			{"CameraConnection",""},
			{"actual_alert_version", actual_version},
			{"hdmi_status", healthcheck_manager.get_prev_healthcheck_result()["hdmi_status"]},
			{"tv_serial_port_status", healthcheck_manager.get_prev_healthcheck_result()["tv_status"]["serial_port_status"]},
			{"wifi_strength", healthcheck_manager.get_prev_healthcheck_result()["wifi_strength"]},
		}},
	};

    auto detected_cameras = Utils::detect_cameras ();
    std::string camStr;
    if (detected_cameras.ptz_usb && detected_cameras.ptz_serial) {
        camStr = "ptz";
    }
    if (detected_cameras.azure_kinect) {
        if (camStr != "") {
            camStr += ",";
        }
        camStr += "AKDK";
    }
    if (detected_cameras.orbbec_astra) {
        if (camStr != "") {
            camStr += ",";
        }
        camStr += "Astra";
    }
    j["Params"]["CameraConnection"] = camStr;
	const auto stdString = j.dump ();
	// https://stackoverflow.com/questions/10767760/correct-way-to-losslessly-convert-to-and-from-stdstring-and-qbytearray
	return QByteArray::fromStdString(stdString);
}

QByteArray Watchdog::make_healthcheck_heartbeat_json () {
	json j = {
		{"health_check", perform_healthcheck()},
	};

	/*
	 * Make healthcheck data compatible with server end.
	 * What we know about the current server end:
	 * 1. Does not support null value
	 * 2. Contains deprecated keys
	*/
	if (j["health_check"]["cpu_load"]["process_time"] == nullptr) {
		j["health_check"]["cpu_load"]["process_time"] = 0.0;
	} 
	if (j["health_check"]["cpu_load"]["uptime"] == nullptr) {
		j["health_check"]["cpu_load"]["uptime"] = 0.0;
	}
	if (j["health_check"]["cpu_usage_percent"] == nullptr) {
		j["health_check"]["cpu_usage_percent"] = 0.0;
	}
	if (j["health_check"]["frames_per_second"] == nullptr) {
		j["health_check"]["frames_per_second"] = 0.0;
	}
	if (j["health_check"]["hdmi_status"] == nullptr) {
		j["health_check"]["hdmi_status"] = "";
	}
	if (j["health_check"]["hw_watchdog_serial_port_status"] == nullptr) {
		j["health_check"]["hw_watchdog_serial_port_status"] = "";
	}
	if (j["health_check"]["kernel_version"] == nullptr) {
		j["health_check"]["kernel_version"] = "";
	}
	if (j["health_check"]["mfr_serial_number"] == nullptr) {
		j["health_check"]["mfr_serial_number"] = "";
	}
	if (j["health_check"]["notification_light_status"]["status"] == nullptr) {
		j["health_check"]["notification_light_status"]["status"] = "";
	}
	if (j["health_check"]["notification_light_status"]["state"] == nullptr) {
		j["health_check"]["notification_light_status"]["state"] = "";
	}
	if (j["health_check"]["speaker_status"]["name"] == nullptr) {
		j["health_check"]["speaker_status"]["name"] = "";
	}
	if (j["health_check"]["speaker_status"]["volume"] == nullptr) {
		j["health_check"]["speaker_status"]["volume"] = "";
	}
	if (j["health_check"]["system_temperature"]["thermal_zone_2"] == nullptr) {
		j["health_check"]["system_temperature"]["thermal_zone_2"] = 0;
	}
	if (j["health_check"]["system_temperature"]["thermal_zone_3"] == nullptr) {
		j["health_check"]["system_temperature"]["thermal_zone_3"] = 0;
	}
	if (j["health_check"]["system_temperature"]["thermal_zone_4"] == nullptr) {
		j["health_check"]["system_temperature"]["thermal_zone_4"] = 0;
	}
	if (j["health_check"]["virc_status"] == nullptr) {
		j["health_check"]["virc_status"] = "";
	}
	if (j["health_check"]["wifi_strength"] == nullptr) {
		j["health_check"]["wifi_strength"] = "";
	}
	j["health_check"]["caremra_status"] = "deprecated";
	j["health_check"]["tv_serial_port_status"] = "deprecated";
	j["health_check"]["notification_light_status"]["notification_light_status"] = "deprecated";
	j["health_check"]["notification_light_status"]["notification_light_state"] = "deprecated";
	j["health_check"]["reboot_reason_and_fix"] = "deprecated";

	const auto stdString = j.dump ();
	// https://stackoverflow.com/questions/10767760/correct-way-to-losslessly-convert-to-and-from-stdstring-and-qbytearray
	return QByteArray::fromStdString(stdString);
}

json json_from_histogram (const MetricHistogram & h) {
	json j = json::array ();
	
	const auto size = h.get_bucket_count ();
	
	for (size_t idx = 0; idx < size; idx++) {
		const auto b = h.read_cumulative_bucket (idx);
		
		j.push_back ({
			b.thresh,
			b.count,
		});
	}
	
	j.push_back ({
		"inf",
		h.get_inf_count (),
	});
	
	return j;
}

QByteArray Watchdog::make_config_json (const std::string & new_nonce) 
{
	const auto & m = metrics;
	const auto iom = io_thread.metrics ();
	const auto & pm = persistent_metrics;
	
	if (! any_io_failures_yet && iom.write_failures >= 1) {
		any_io_failures_yet = true;
		logger.write_line ("Detected first I/O error for this instance");
	}
	
	const auto now = alertwatch_monotonic_time ();
	if (now >= next_day_ms) {
		while (now >= next_day_ms) {
			next_day_ms += 86400 * 1000;
		}
		
		logger.write_line ("Cumulative I/O failures for this instance: " + std::to_string (iom.write_failures));
		
		const auto instance_id_std = instance_id.toUtf8 ().toStdString ();
		const auto ontime_ms = PersistentMetrics::aw_ontime_read (instance_id_std, now);
		
		logger.write_line ("Cumulative ontime ms for this system: " + std::to_string (ontime_ms));
	}
	
	const auto status_field_names = get_status_field_names ();
	json status = json::object ();
	
	for (uint32_t i = 0; i < (uint32_t)EStatusField::COUNT; i++) {
		status [status_field_names [i]] = last_status.fields [i];
	}
	
	json persistent_metrics = json::object ();
	
	for (const auto & counter: pm.counters) {
		persistent_metrics [counter.key] = counter.value;
	}
	
	const auto config_json = config.to_json ();
	
	json params = {
		{"status", status},
		{"metrics_v2", {
			{"va_launch_count", m.va_launch_count},
			{"sensor_reset_count", m.sensor_reset_count},
			{"ptth_launch_count", m.ptth_launch_count},
			{"dropbear_launch_count", m.dropbear_launch_count},
			{"updater_launch_count", m.updater_launch_count},
			{"heartbeat_histo", json_from_histogram (m.heartbeat_histo)},
		}},
		{"io_metrics_v2", {
			{"queue_length", iom.queue_length},
			{"us_per_op_smoothed", iom.us_per_op_smoothed},
			{"write_failures", iom.write_failures},
			{"last_write_succeeded", iom.last_write_succeeded},
			{"wifi_connect_count", wifi_manager.get_connect_count ()},
			{"ops_histo", json_from_histogram (iom.ops_histo)},
		}},
		{"persistent_metrics", persistent_metrics},
		
		// The effective configuration, from flattening the cloud, local, and versioned
		// configs together.
		{"config", config_json},
		
		// A cryptographic nonce (completely random number) to defeat replay attacks
		// on the cloud config feature.
		{"nonce", new_nonce},
		
		{"platform", Platform::name ()},
		
		{"va_hb", va_heartbeat_state.get_last_heartbeat ().toStdString ()},
	};
	
	if (config.enable_effective_config) {
		params ["config_va_b64"] = to_base64 (readFileToStdString ("/run/virtualert/merged-config-IMPYXMAK.json", 50000));
	}
	
	params ["health_check"] = healthcheck_manager.get_prev_healthcheck_result();
	params ["no_bed_in_room"] = va_heartbeat_state.get_parsed_heartbeats().new_hb.no_bed_in_room.toStdString();
	
	const json j = {
		{"Action", "heartbeat"},
		{"Params", params},
	};
	
	const auto s = j.dump ();
	
	// https://stackoverflow.com/questions/10767760/correct-way-to-losslessly-convert-to-and-from-stdstring-and-qbytearray
	return QByteArray::fromStdString(s);
}

optional <QString> get_optional_str (const json & j, const string & key) {
	try {
		const auto iter = j.find (key);
		if (iter == j.end ()) {
			return nullopt;
		}
		else {
			return optional <QString> (QString::fromStdString (*iter));
		}
	}
	catch (const nlohmann::json::exception &) {
		return nullopt;
	}
}

optional <bool> get_optional_bool (const json & j, const string & key) {
	try {
		const auto iter = j.find (key);
		if (iter == j.end ()) {
			return nullopt;
		}
		else {

			// return optional <bool> (*iter);
			return *iter == "true" ? true : false;
		}
	}
	catch (const nlohmann::json::exception&) {
		return nullopt;
	}
}

QString get_string (const json & j, const string & key) {
	try {
		const auto iter = j.find (key);
		if (iter == j.end ()) {
			return QString ();
		}
		
		const auto value = *iter;
		
		if (! value.is_string ()) {
			return QString ();
		}
		
		return QString::fromStdString (value);
	}
	catch (const nlohmann::json::exception &) {
		return QString ();
	}
}

bool get_on_off_bool (const json & j, const string & key) {
	const QString s = get_string (j, key);
	
	if (s == "on") {
		return true;
	}
	else {
		return false;
	}
}

HeartbeatReply::HeartbeatReply (const string &s)
	: valid (false),
	  server_wants_alert_on (false),
	  Violent_Type (),
	  Expected_Alert_Version (),
	  Volume (),
	  Language (),
	  Opaque () {
	json j;
	try {
		j = json::parse (s);
	}
	catch (const nlohmann::json::exception &) {
		qDebug() << "JSON is not valid";
		return;
	}
	
	if (! j.is_object ()) {
		qDebug() << "JSON is not object";
		return;
	}
	
	server_wants_alert_on = get_on_off_bool (j, "Command");
	
	risk = get_string (j, "Risk");
	room_no = get_string (j, "RoomNo");

	Violent_Type = get_optional_str (j, "Violent_Type");
	Expected_Alert_Version = get_optional_str (j, "Expected_Alert_Version");
	Volume = get_optional_str (j, "Volume");
	Language = get_optional_str (j, "Language");
	VitalWatchCommand = get_on_off_bool (j, "VitalWatchCommand");
	Video_Conference_Url = get_string (j, "Video_Conference_Url");
	DisableRemote = get_optional_bool (j, "DisableRemote");

	const auto opaque_iter = j.find ("Opaque");
	if (opaque_iter != j.end ()) {
		const auto opaque_value = *opaque_iter;
		if (opaque_value.is_object ()) {
			for (const auto & [key, value]: opaque_value.items ()) {
				try {
					const auto kvp = KeyValuePair {
						QString::fromStdString (key),
						QString::fromStdString (value),
					};
					
					Opaque.push_back (kvp);
					//qDebug() << kvp.key << kvp.value;
				}
				catch (const std::exception &) {
					
				}
			}
		}
		else {
			// qDebug() << "Opaque is not a map";
		}
	}
	else {
		//qDebug() << "No Opaque map";
	}
	
	valid = true;
}

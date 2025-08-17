#include "watchdog.h"

#include <fstream>
#include <iostream>
#include <unordered_set>

#include <QCryptographicHash>
#include <QDebug>
#include <QDomDocument>
#include <QFile>
#include <QUdpSocket>

#include "base64.h"
#include "json.hpp"
#include "Tracy.hpp"

#include "cloud-config.h"
#include "heartbeat.h"
#include "ping-server.h"
#include "utils.h"
#include "http_request.h"

using json = nlohmann::json;
using namespace std;

size_t write_callback (char * ptr, size_t, size_t nmemb, void * userdata);

QString bool_to_string (bool b) {
	if (b) {
		return "true";
	}
	else {
		return "false";
	}
}

void Watchdog::get_status (AlertStatus & status, const QDateTime & utc_now) {
	ZoneScoped;
	
	// Write everything that AlertWatch knows
	
	bool state_changed = false;
	const auto aw_monotonic = alertwatch_monotonic_time ();
	const bool alert_is_on = alert_process.state () == QProcess::Running;
	
	hang_checkpoint ("UHUOLFMJ");
	
	if (aw_monotonic - last_monotonic > 8000) {
		// AlertWatch hung for 8 seconds
		
		if (alert_is_on) {
			logger.write_line ("AlertWatchHangAlertRunning");
			hang_logger.line (io_thread, "AlertWatchHangAlertRunning");
			persistent_metrics = PersistentMetrics::count_event (PersistentMetrics::Event::AlertWatchHangAlertRunning);
		}
		else {
			logger.write_line ("AlertWatchHangAlertNotRunning");
			hang_logger.line (io_thread, "AlertWatchHangAlertNotRunning");
			persistent_metrics = PersistentMetrics::count_event (PersistentMetrics::Event::AlertWatchHangAlertNotRunning);
		}
	}
	
	last_monotonic = aw_monotonic;
	
	status.set (EStatusField::VersionFolder, actual_version);
	status.set (EStatusField::ExpectedVersion, get_expected_version ());
	status.set (EStatusField::AlertWatchSerialNumber, config.serial_number);
	status.set (EStatusField::MachineId, state.get_machine_id ());
	status.set (EStatusField::InstanceId, instance_id);
	
	state_changed |= status.set (EStatusField::ServerWantsAlertOn, server_wants_alert_on);
	state_changed |= status.set (EStatusField::AlertIsOn, alert_is_on);
	
	status.set (EStatusField::CallIsOn, decision_input.running_chromium);
	status.set (EStatusField::ServerWantsVideoCall, decision_input.server_video_command);
	status.set (EStatusField::RiskLevel, dynamic_settings.Risk);
	status.set (EStatusField::ViolentType, dynamic_settings.ViolentType);
	status.set (EStatusField::AlertWatchLastCurlCode, last_curl_code);
	status.set (EStatusField::AlertWatchLastHttpCode, last_http_code);
	
	if (last_curl_code == "0" && last_http_code == "200") {
		metrics.aw_online_count += 1;
	}
	else {
		metrics.aw_offline_count += 1;
	}
	
	status.set (EStatusField::AlertWatchMonotonicTime, aw_monotonic);
	// status.set (EStatusField::AlertWatchUtcTime, utc_now.toString (Qt::ISODate));
	
	if (QFile::exists ("/dev/ir_remote")) {
		status.set (EStatusField::IrReceiver, "flirc");
	}
	else if (QFile::exists ("/dev/ir_nuc")) {
		status.set (EStatusField::IrReceiver, "nuc_internal");
	}
	else if (QFile::exists ("/dev/vst_virc")) {
		status.set (EStatusField::IrReceiver, "virc");
	}
	else {
		status.set (EStatusField::IrReceiver, "none");
	}
	
	{
		const auto already_missing = error_codes.v4l2_loopback_missing;
		error_codes.v4l2_loopback_missing = ! video_loopback_exists ();
		
		if (error_codes.v4l2_loopback_missing && ! already_missing) {
			logger.write_line ("DDXKE2ZQ WARN: video loopback device doesn't exist. Video calling will not work on this NUC.");
		}
	}
	
	status.set (EStatusField::ErrorCode, error_codes.compute ());
	
	// Write everything that VirtuAlert knows
	
	QString va_last_curl_code;
	QString va_last_http_code;
	
	if (! va_heartbeat_state.get_last_heartbeat ().isEmpty ()) {
		// Copied, see cookie TRU7AZIK
		
		QDomDocument heartbeat_xml;
		heartbeat_xml.setContent (va_heartbeat_state.get_last_heartbeat ());
		const auto attributes = heartbeat_xml.documentElement ().attributes ();
		
		for (int i = 0; i < attributes.count (); i++) {
			const auto attr = attributes.item (i).toAttr ();
			const auto name = attr.name ();
			const auto value = attr.value ();
			
			EStatusField key = EStatusField::COUNT;
			bool affects_state_change = false;
			
			if (name == "serialNumber") {
				key = EStatusField::VirtuAlertSerialNumber;
			}
			else if (name == "last_curl_code") {
				key = EStatusField::VirtuAlertLastCurlCode;
				va_last_curl_code = value;
			}
			else if (name == "last_https_code") {
				key = EStatusField::VirtuAlertLastHttpCode;
				va_last_http_code = value;
			}
			else if (name == "pause_status") {
				key = EStatusField::PauseState;
				affects_state_change = true;
			}
			else if (name == "type") {
				key = EStatusField::MonitoringCalibrationState;
				affects_state_change = true;
			}
			// else if (name == "frames") {
			// 	key = EStatusField::FramesProcessed;
			// }
			// else if (name == "client_time") {
			// 	key = EStatusField::VirtuAlertEpochTime;
			// }
			// else if (name == "time") {
			// 	key = EStatusField::VirtuAlertCalendarTime;
			// }
			else if (name == "mode") {
				key = EStatusField::MonitoringMode;
			}
			else if (name == "view_status") {
				key = EStatusField::ViewStatus;
			}
			else {
				// Unknown field
			}
			
			if (key < EStatusField::COUNT) {
				const bool changed = status.set (key, value);
				if (affects_state_change) {
					state_changed |= changed;
				}
			}
		}
	}
	
	if (va_last_curl_code == "0" && (va_last_http_code == "200" || va_last_http_code == "400")) {
		metrics.va_online_count += 1;
	}
	else {
		metrics.va_offline_count += 1;
	}
	
	if (state_changed) {
		status.set (EStatusField::LastStateChangeTime, aw_monotonic);
	}
}

QString to_qstring (const string & s) {
	return QString::fromUtf8 (QByteArray::fromStdString (s));
}

void add_xml_tag_string (
	QDomNode & root, 
	const QString & name, 
	const QString & value
) {
	auto doc = root.ownerDocument ();
	auto text = doc.createTextNode (value);
	auto child = doc.createElement (name);
	
	child.appendChild (text);
	root.appendChild (child);
}

QDomNode add_xml_tag (
	QDomNode & root, 
	const QString & name
) {
	auto doc = root.ownerDocument ();
	
	const auto existing_child = root.firstChildElement (name);
	if (existing_child.isNull ()) {
		auto child = doc.createElement (name);
		
		root.appendChild (child);
		return child;
	}
	else {
		return existing_child;
	}
}

enum class SepParseError {
	NoError,
	SepVersionUnknown,
	Base64Decode,
	EpVersionUnknown,
	MachineIdMismatch,
	CategoryShouldBeObject,
};

string error_name (const SepParseError e) {
	switch (e) {
		case SepParseError::SepVersionUnknown: return "SEP version unknown";
		case SepParseError::Base64Decode: return "Base64 decoding failed";
		case SepParseError::EpVersionUnknown: return "EP version unknown";
		case SepParseError::MachineIdMismatch: return "EP is not for our machine ID";
		case SepParseError::CategoryShouldBeObject: return "Category should be JSON object";
		default: return "Unknown error";
	}
}

// https://stackoverflow.com/a/41753612
// CC BY-SA 3.0

class SepParseException: public runtime_error {
public:
	SepParseError err;
	
	SepParseException (SepParseError e): runtime_error (error_name (e)), err (e) {}
};

struct SepParseOutput {
	string virtu_alert;
	json alert_watch;
	bool restart_virtualert;
};

struct ResponseParseOutput {
	string sep;
	optional <int64_t> sshd_enable_until;
	vector <string> sshd_authorized_keys;
};

// Throws on failure

ResponseParseOutput try_parse_response (
	const string & response_bytes
) {
	const json response = json::parse (response_bytes);
	ResponseParseOutput output;
	
	output.sep = static_cast<std::string>(response.at ("config_sep"));
	
	const json sshd = response.at ("sshd");
	const auto sshd_enable_until = sshd.at ("enable_until");
	if (sshd_enable_until.is_number ()) {
		output.sshd_enable_until = sshd_enable_until;
	}
	
	if (sshd.contains ("authorized_keys")) {
		const auto sshd_authorized_keys = sshd.at ("authorized_keys");
		output.sshd_authorized_keys = sshd_authorized_keys.get <vector <string>> ();
	}
	
	return output;
}

struct Field {
	string key;
	
	// Reserved for future constraints
};

struct Category {
	string key;
	vector <Field> fields;
};

QDomDocument json_va_config_to_xml_denylist (
	const json & va_config,
	const QString & serial_number,
	const vector <Category> & denylist
) {
	if (! va_config.is_object ()) {
		throw SepParseException (SepParseError::CategoryShouldBeObject);
	}
	
	QDomDocument doc;
	doc.setContent (QString ("<settings></settings>"));
	
	auto node_list = doc.elementsByTagName ("settings");
	if (node_list.isEmpty ()) {
		throw runtime_error ("Unreachable XML error");
	}
	
	auto xml_root = node_list.at (0);
	
	auto xml_category = add_xml_tag (xml_root, "AlertCurlUploaderSettings");
	add_xml_tag_string (xml_category, "sensor_serialNumber", serial_number);
	
	for (const auto & category: denylist) {
		const auto json_category = va_config.find (category.key);
		if (json_category == va_config.end ()) {
			continue;
		}
		
		for (const auto & field: category.fields) {
			const auto json_field = json_category->find (field.key);
			if (json_field == json_category->end ()) {
				continue;
			}
			
			throw runtime_error ("JSON config contained denied field");
		}
	}
	
	// No denied fields, so dump everything into the XML
	
	for (auto it = va_config.begin (); it != va_config.end (); ++it) {
		const auto & key = it.key ();
		const auto & json_category = it.value ();
		auto xml_category = add_xml_tag (xml_root, to_qstring (key));
		
		for (auto it = json_category.begin (); it != json_category.end (); ++it) {
			const auto & key = it.key ();
			const auto & value = it.value ();
			
			add_xml_tag_string (xml_category, to_qstring (key), to_qstring (value));
		}
	}
	
	return doc;
}

// Throws on errors

QDomDocument json_va_config_to_xml_allowlist (
	const json & va_config,
	const QString & serial_number,
	const vector <Category> & allowlist
) {
	if (! va_config.is_object ()) {
		throw SepParseException (SepParseError::CategoryShouldBeObject);
	}
	
	// While we check the allowlist, construct the XML file for VirtuAlert.
	
	QDomDocument doc;
	doc.setContent (QString ("<settings></settings>"));
	
	auto node_list = doc.elementsByTagName ("settings");
	if (node_list.isEmpty ()) {
		throw runtime_error ("Unreachable XML error");
	}
	
	auto xml_root = node_list.at (0);
	
	{
		// TODO: Fix this if we ever allow any other AlertCurlUploaderSettings
		// to be changed by cloud config
		
		auto xml_category = add_xml_tag (xml_root, "AlertCurlUploaderSettings");
		add_xml_tag_string (xml_category, "sensor_serialNumber", serial_number);
	}
	
	for (const auto & category: allowlist) {
		const auto & key = category.key;
		const auto c_iter = va_config.find (key);
		if (c_iter == va_config.end ()) {
			// This is okay - The category is just unspecified
			continue;
		}
		const json & c = *c_iter;
		if (! c.is_object ()) {
			throw SepParseException (SepParseError::CategoryShouldBeObject);
		}
		
		auto xml_category = add_xml_tag (xml_root, to_qstring (category.key));
		
		for (const auto & field: category.fields) {
			const auto & key = field.key;
			const auto k_iter = c.find (key);
			if (k_iter == c.end ()) {
				// This is okay - The field is just unspecified
				continue;
			}
			const string value = *k_iter;
			
			add_xml_tag_string (xml_category, to_qstring (field.key), to_qstring (value));
		}
	}
	
	return doc;
}

string xml_to_string (const QDomDocument & doc) {
	return doc.toString ().toUtf8 ().toStdString ();
}

optional <string> try_json_to_xml_allowlist (const json & input, const QString & serial_number, const vector <Category> & allowlist)
{
	try {
		const auto doc = json_va_config_to_xml_allowlist (input, serial_number, allowlist);
		return xml_to_string (doc);
	}
	catch (exception &) {
		return nullopt;
	}
}

optional <string> try_json_to_xml_denylist (const json & input, const QString & serial_number, const vector <Category> & denylist)
{
	try {
		const auto doc = json_va_config_to_xml_denylist (input, serial_number, denylist);
		return xml_to_string (doc);
	}
	catch (exception &) {
		return nullopt;
	}
}

vector <Category> make_allowlist () {
	return vector <Category> {
		{ "AlertGeneratorSettings", {
			{ "alertHeightOffBed_min_low_th_cm" },
			{ "alertHeightOffBed_min_high_th_cm" },
			{ "secondPersonBlockTime_short_ms" },
			{ "secondPersonBlockTime_medium_ms" },
			{ "tooShortSinceLastLowHeightOffBed_limit_ms" },
			{ "enableBlackAlertNarrowArm" },
			{ "enableBlackAlertLowRatioOutsideExtendedBedCuboid" },
			{ "enableBlockAlertWithCurtainCheck" },
			{ "enableStrictSecondPersonBlocking" },
		}},
		{ "AudioPlayerSettings", {
			{ "audioFileName_alert" },
			{ "repeatingAudioInterval_ms" },
			{ "enableRepeatingAlertAudio" },
			{ "mute_everything" },
		}},
		{ "BedDetectorSettings", {
			{ "BedWidth_cm" },
		}},
		{ "BedInfoSettings", {
			{ "BedLength_max_TH_cm" },
			{ "BedLength_min_TH_cm" },
			{ "BedLength_pre_known_cm" },
		}},
		{ "ChairAlertGeneratorSettings", {
			{ "blobInfoHistoryTime_ms" },
			{ "repeatedAlertBlockTime_ms" },
		}},
		{ "ChairCalibratorSettings", {
			{ "enable_marker_based_calibration" },
			{ "enforce_chair_calibration" },
		}},
		{ "DebugDataRecorder", {
			{ "enable" },
		}},
		{ "Distortion_Corrector_settings", {
			{ "distortion_scale_factor_limit_max" },
		}},
		{ "DynamicSettings", {
			{ "gain_dayTime" },
			{ "gain_nightTime" },
			{ "gain_nightTime_alert" },
			{ "daytime_begin_hour" },
			{ "daytime_end_hour" },
			{ "volume" },
		}},
		{ "FloorDetectorSettings", {
			{ "floorPixelRatioTH" },
			{ "distance_belowFloor_TH_cm" },
			{ "delta_distance_fromFloor_TH_cm" },
			{ "ratio_area_below_floor_max" },
		}},
		{ "FloorSmootherSettings", {
			{ "floor_queue_size_limit" },
			{ "smoothFloorDiffTH" },
			{ "rawFloorDiffTH" },
		}},
		{ "ForeTrackerSettings", {
			{ "sinceLastLow_heightOffBed_Th_cm" },
		}},
		{ "GeneralSetting", {
			{ "localNurseInBlockingTime_seconds" },
			{ "localVisitorInBlockingTime_seconds" },
			{ "cameraUpsideDown" },
			{ "enableNoForeResume" },
			{ "minimal_localNurseInBlockingTime_seconds" },
			{ "minimal_localVisitorInBlockingTime_seconds" },
			{ "printThreadingDebug" },
		}},
		{ "SingleTrackerSettings", {
			{ "min_shadowArea_secondPerson_Th_sqcm" },
		}},
		{ "Wall_DetectorSettings", {
			{ "skip_back_wall_detection" },
		}},
	};
}

vector <Category> make_denylist () {
	return vector <Category> {
		{ "AlertCurlUploaderSettings", {
			{ "webServerAddress" },
			{ "sensor_serialNumber" },
		}},
	};
}

struct TestCaseCloudConfig {
	json input;
	optional <string> expected;
};

int cloud_config_test () {
	const auto denylist = make_denylist ();
	const auto allowlist = make_allowlist ();
	
	const QString serial_number ("00000000");
	
	const vector <TestCaseCloudConfig> allow_cases {
		{
			json {
				{ "DynamicSettings", {
					{ "impulsive_patient", "true" },
				}},
			},
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n <DynamicSettings/>\n</settings>\n",
		},
		{
			json {
				{ "AlertCurlUploaderSettings", {
					{ "bogus", "true" },
				}},
			},
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n</settings>\n",
		},
	};
	
	const vector <TestCaseCloudConfig> deny_cases {
		{ 
			json {
				{ "DynamicSettings", {
					{ "impulsive_patient", "true" },
				}},
			},
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n <DynamicSettings>\n  <impulsive_patient>true</impulsive_patient>\n </DynamicSettings>\n</settings>\n",
		},
		{
			json {
				{ "AlertCurlUploaderSettings", {
					{ "bogus", "true" },
				}},
			},
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n  <bogus>true</bogus>\n </AlertCurlUploaderSettings>\n</settings>\n",
		},
		{
			json {
				{ "AlertCurlUploaderSettings", {
					{ "webServerAddress", "www.example.com/evil" },
				}},
			},
			nullopt,
		},
	};
	
	const vector <TestCaseCloudConfig> both_cases {
		{ 
			json::object (),
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n</settings>\n",
		},
		{
			json {
				{ "AudioPlayerSettings", {
					{ "mute_everything", "false" },
				}},
				{ "DynamicSettings", {
					{ "gain_dayTime", "1.0" },
				}},
			},
			"<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>00000000</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n <AudioPlayerSettings>\n  <mute_everything>false</mute_everything>\n </AudioPlayerSettings>\n <DynamicSettings>\n  <gain_dayTime>1.0</gain_dayTime>\n </DynamicSettings>\n</settings>\n",
		},
	};
	
	for (const auto & test_case: allow_cases) {
		const auto actual = try_json_to_xml_allowlist (test_case.input, serial_number, allowlist);
		
		if (actual != test_case.expected) {
			cout << "cloud_config_test failed on allowlist case" << endl;
			cout << "Expected `" << test_case.expected.value_or ("(error)") << "`" << endl;
			cout << "Actual `" << actual.value_or ("(error)") << "`" << endl;
			return 1;
		}
	}
	
	for (const auto & test_case: deny_cases) {
		const auto actual = try_json_to_xml_denylist (test_case.input, serial_number, denylist);
		
		if (actual != test_case.expected) {
			cout << "cloud_config_test failed on denylist case" << endl;
			cout << "Expected `" << test_case.expected.value_or ("(error)") << "`" << endl;
			cout << "Actual `" << actual.value_or ("(error)") << "`" << endl;
			return 1;
		}
	}
	
	for (const auto & test_case: both_cases) {
		const auto actual_allow = try_json_to_xml_allowlist (test_case.input, serial_number, allowlist);
		
		if (actual_allow != test_case.expected) {
			cout << "cloud_config_test failed on both/allowlist case" << endl;
			cout << "Expected `" << test_case.expected.value_or ("(error)") << "`" << endl;
			cout << "Actual `" << actual_allow.value_or ("(error)") << "`" << endl;
			return 1;
		}
		
		const auto actual_deny = try_json_to_xml_denylist (test_case.input, serial_number, denylist);
		
		if (actual_deny != test_case.expected) {
			cout << "cloud_config_test failed on both/denylist case" << endl;
			cout << "Expected `" << test_case.expected.value_or ("(error)") << "`" << endl;
			cout << "Actual `" << actual_deny.value_or ("(error)") << "`" << endl;
			return 1;
		}
	}
	
	return 0;
}

// Tries to parse a Signed Edit Proposal.
// Throws exceptions on failure.

SepParseOutput try_parse_sep (
	const string & sep_bytes,
	bool enable_require_config_signature,
	const NonceList & config_nonces,
	const QString & serial_number,
	const string & machine_id
) {
	const json signed_edit_proposal = json::parse (sep_bytes);
	
	const string version = signed_edit_proposal.at ("version");
	
	if (version != "2020-11Nov-24") {
		throw SepParseException (SepParseError::SepVersionUnknown);
	}
	
	const string edit_proposal_b64 = signed_edit_proposal.at ("edit_proposal_b64");
	
	if (enable_require_config_signature) {
		// Verify the crypto
		const json signatures = signed_edit_proposal.at ("signatures");
		const auto publicKey = readFile ("installed-version/AlertWatch/keyring-configs.json");
		
		if (verify_json_signature (
			signatures, 
			(const uint8_t *)edit_proposal_b64.c_str (), 
			edit_proposal_b64.size (), 
			publicKey
		) != 0) {
			throw logic_error ("Signature couldn't be verified");
		}
	}
	
	string edit_proposal_str;
	if (! Base64::Decode (edit_proposal_b64, &edit_proposal_str)) {
		// Not covered by tests
		throw SepParseException (SepParseError::Base64Decode);
	}
	
	const json edit_proposal = json::parse (edit_proposal_str);
	
	if (enable_require_config_signature) {
		// Verify some other security things inside the crypto boundary
		const string sensor_nonce = edit_proposal.at ("sensor_nonce");
		
		if (! config_nonces.nonce_is_valid (sensor_nonce)) {
			// This is really common and it just means the server didn't edit our config
			// TODO: Hide it from normal output.
			throw logic_error ("sensor_nonce is invalid or expired");
		}
	}
	const string ep_version = edit_proposal.at ("version");
	
	if (ep_version != "mef_HW7GRDHM_2020_12Dec_02") {
		throw SepParseException (SepParseError::EpVersionUnknown);
	}
	
	const string actual_machine_id = edit_proposal.at ("machine_id");
	if (actual_machine_id != machine_id) {
		throw SepParseException (SepParseError::MachineIdMismatch);
	}
	const bool restart_virtualert = edit_proposal.at ("restart_virtualert");
	const json configs = edit_proposal.at ("configs");
	const json va_config = configs.at ("virtu_alert");
	
	json aw_config = json::object ();
	try {
		aw_config = configs.at ("alert_watch").at ("root");
	}
	catch (const json::exception &) {
		// If there's no AW config, just leave it empty
	}
	
	const auto denylist = make_denylist ();
	//const auto allowlist = make_allowlist ();
	
	const auto doc = json_va_config_to_xml_denylist (va_config, serial_number, denylist);
	
	return SepParseOutput {
		xml_to_string (doc),
		aw_config,
		restart_virtualert,
	};
}

enum class Output {
	Unknown,
	Good,
	JsonError,
	SepParseError,
};

string output_type_name (const Output x) {
	switch (x) {
		case Output::Good: return "Good";
		case Output::JsonError: return "JsonError";
		case Output::SepParseError: return "SepParseError";
		default: throw logic_error ("Unhandled enum");
	}
}

string to_base64 (const string & s) {
	string output;
	Base64::Encode (s, &output);
	return output;
}

// The Orbbec's version of Qt doesn't have SHA3, so I'm going to keep using
// SHA2 for a while to avoid adding more dependencies.
// To make it easy to fix in the future, I'm adding a prefix so it's kind of
// multi-hash.

string config_hash (const string & b) {
	QCryptographicHash h (QCryptographicHash::Sha256);
	h.addData (b.data (), b.size ());
	return "sha256:" + h.result ().toHex ().toStdString ();
}

int sep_parse_test () {
	{
		string input;
		for (uint32_t i = 0; i < 256; i++) {
			const char c = i;
			input.push_back (c);
		}
		
		const auto actual = config_hash (input);
		const string expected ("sha256:40aff2e9d2d8922e47afd4648e6967497158785fbd1da870e7110266bf944880");
		
		if (actual != expected) {
			cerr << "Hash of test input is '" << actual << "'" << endl;
			cerr << "Expected '" << expected << "'" << endl;
			return 1;
		}
		
		if (config_hash ("") != "sha256:e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") {
			cerr << "Hash of empty input is wrong" << endl;
			return 1;
		}
	}
	
	struct ExpectedOutput {
		string virtu_alert;
		Output expected_type;
		SepParseError sep_error;
		
		ExpectedOutput (Output et):
			virtu_alert (),
			expected_type (et),
			sep_error (SepParseError::NoError)
		{}
		
		ExpectedOutput (SepParseError et):
			virtu_alert (),
			expected_type (Output::SepParseError),
			sep_error (et)
		{}
		
		ExpectedOutput (const char * s):
			virtu_alert (s),
			expected_type (Output::Good),
			sep_error (SepParseError::NoError)
		{}
		
		ExpectedOutput (string s):
			virtu_alert (s),
			expected_type (Output::Good),
			sep_error (SepParseError::NoError)
		{}
	};
	
	struct TestCase {
		string input;
		ExpectedOutput expected;
	};
	
	const string blank_settings = "<settings>\n <AlertCurlUploaderSettings>\n  <sensor_serialNumber>bogus</sensor_serialNumber>\n </AlertCurlUploaderSettings>\n</settings>\n";
	
	vector <TestCase> test_cases {
		{"This is not JSON!", Output::JsonError},
		{json ().dump (), Output::JsonError},
		{json {
			{"version", 0},
		}.dump (), Output::JsonError},
		{json {
			{"version", "bogus"},
		}.dump (), SepParseError::SepVersionUnknown},
		{json {
			{"version", "2020-11Nov-24"},
		}.dump (), Output::JsonError},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", "~~~"},
		}.dump (), Output::JsonError},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "bogus"},
				}.dump ()
			)},
		}.dump (), SepParseError::EpVersionUnknown},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
				}.dump ()
			)},
		}.dump (), Output::JsonError},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
					{"restart_virtualert", false},
					{"configs", {
						{"virtu_alert", {}},
					}},
				}.dump ()
			)},
		}.dump (), Output::JsonError},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
					{"restart_virtualert", false},
					{"machine_id", "abcdef"},
					{"configs", {
						{"virtu_alert", "bogus"},
					}},
				}.dump ()
			)},
		}.dump (), SepParseError::CategoryShouldBeObject},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
					{"restart_virtualert", false},
					{"machine_id", "abcdef"},
					{"configs", {
						{"virtu_alert", {
							{"AudioPlayerSettings", "bogus"},
						}},
					}},
				}.dump ()
			)},
		}.dump (), Output::JsonError},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
					{"restart_virtualert", false},
					{"machine_id", "abcdef"},
					{"configs", {
						{"virtu_alert", {}},
					}},
				}.dump ()
			)},
		}.dump (), SepParseError::CategoryShouldBeObject},
		{json {
			{"version", "2020-11Nov-24"},
			{"edit_proposal_b64", to_base64 (
				json {
					{"version", "mef_HW7GRDHM_2020_12Dec_02"},
					{"restart_virtualert", false},
					{"machine_id", "abcdef"},
					{"configs", {
						{"virtu_alert", json::object ()},
					}},
				}.dump ()
			)},
		}.dump (), blank_settings},
	};
	
	NonceList nl;
	
	for (const auto & test_case: test_cases) {
		Output actual_type = Output::Unknown;
		SepParseError actual_sep_error = SepParseError::NoError;
		SepParseOutput actual;
		
		try {
			actual = try_parse_sep (test_case.input, false, nl, "bogus", "abcdef");
			actual_type = Output::Good;
		}
		catch (const json::exception & e) {
			actual_type = Output::JsonError;
			if (test_case.expected.expected_type != actual_type) {
				cerr << "Failed on `" << test_case.input << "`" << endl;
				cerr << "Expected type: '" << output_type_name (test_case.expected.expected_type) << "'" << endl;
				cerr << "Actual type:   '" << output_type_name (actual_type) << "'" << endl;
				cerr << e.what () << endl;
				return 1;
			}
		}
		catch (SepParseException & e) {
			actual_type = Output::SepParseError;
			actual_sep_error = e.err;
			
			if (test_case.expected.expected_type != actual_type) {
				cerr << "Failed on `" << test_case.input << "`" << endl;
				cerr << "Expected type: '" << output_type_name (test_case.expected.expected_type) << "'" << endl;
				cerr << "Actual type:   '" << output_type_name (actual_type) << "'" << endl;
				cerr << e.what () << endl;
				return 1;
			}
		}
		
		if (test_case.expected.expected_type != actual_type) {
			cerr << "Failed on `" << test_case.input << "`" << endl;
			cerr << "Expected type: '" << output_type_name (test_case.expected.expected_type) << "'" << endl;
			cerr << "Actual type:   '" << output_type_name (actual_type) << "'" << endl;
			return 1;
		}
		if (test_case.expected.virtu_alert != actual.virtu_alert) {
			cerr << "Failed on `" << test_case.input << "`" << endl;
			cerr << "Expected: '" << test_case.expected.virtu_alert << "'" << endl;
			cerr << "Actual:   '" << actual.virtu_alert << "'" << endl;
			return 1;
		}
		if (test_case.expected.sep_error != actual_sep_error) {
			cerr << "Failed on `" << test_case.input << "`" << endl;
			cerr << "Expected: '" << error_name (test_case.expected.sep_error) << "'" << endl;
			cerr << "Actual:   '" << error_name (actual_sep_error) << "'" << endl;
			return 1;
		}
	}
	
	return 0;
}

// Call this at startup. Reloads the SEP bytes from disk so we can configure
// VirtuAlert without waiting for the config server's response.

void Watchdog::try_reload_cloud_config () {
	const string filename ("alert_watch_persistent/cloud_config.json");
	
	ifstream f;
	f.open (filename, ifstream::binary);
	if (! f.is_open ()) {
		return;
	}
	
	// Seek to the end, measure the file length, seek back to the beginning.
	// C++ is a bad language.
	
	f.seekg (0, ifstream::end);
	const auto length = f.tellg ();
	f.seekg (0, ifstream::beg);
	
	string sep_bytes;
	sep_bytes.resize (length);
	
	f.read (sep_bytes.data (), sep_bytes.size ());
	
	// De-dupe cookie YKR2OT26
	SepParseOutput spo;
	try {
		spo = try_parse_sep (
			sep_bytes, 
			config.enable_require_config_signature,
			cloud_config.nonces,
			config.serial_number,
			state.get_machine_id ().toStdString ()
		);
	}
	catch (exception & e) {
		cerr << "Can't apply cloud config: " << e.what () << endl;
		return;
	}
	
	cerr << "Configs verified, saving to files and reloading." << endl;
	
	save_cloud_config (sep_bytes, spo);
	reload_alertwatch_config (config, initial_config, logger);
	tick_system_control (); // Refresh timezone, TLS certs, other system stuff
	
	// DRY, cookie HHKOJP3N
	
	cloud_config.last_applied = sep_bytes;
	cloud_config.last_applied_hash = config_hash (cloud_config.last_applied);
	last_status.set (EStatusField::CloudConfigLastApplied, cloud_config.last_applied_hash);
	cloud_config.last_received = sep_bytes;
	cloud_config.last_received_hash = config_hash (cloud_config.last_received);
	last_status.set (EStatusField::CloudConfigLastReceived, cloud_config.last_received_hash);
}

bool Watchdog::save_cloud_config (
	const string & sep_bytes,
	const SepParseOutput & spo
) {
	{
		const string filename ("alert_watch_persistent/cloud_config.json");
		const string temp_name = filename + ".temp";
		
		ofstream f;
		f.open (temp_name, ofstream::binary);
		if (f.is_open ()) {
			f.write (sep_bytes.data (), sep_bytes.size ());
		}
		else {
			cerr << "Couldn't save cloud config layers" << endl;
			return false;
		}
		
		f.close ();
		
		// The atomic rename trick isn't perfect, but it's better than nothing.
		
		rename (temp_name.c_str (), filename.c_str ());
	}
	
	{
		ofstream f;
		f.open ("dynamicSettings-config.xml", ofstream::binary);
		if (f.is_open ()) {
			f << spo.virtu_alert;
		}
		else {
			cerr << "Couldn't save new cloud VirtuAlert dynamic settings" << endl;
			return false;
		}
	}
	
	{
		const string filename ("watchdog-config-cloud.json");
		const auto temp_name = filename + ".temp";
		
		ofstream f;
		f.open (temp_name, ofstream::binary);
		if (f.is_open ()) {
			f << spo.alert_watch;
		}
		else {
			cerr << "Couldn't save AlertWatch cloud config" << endl;
			return false;
		}
		
		rename (temp_name.c_str (), filename.c_str ());
	}
	
	return true;
}

bool Watchdog::apply_cloud_config (const string & sep_bytes) {
	// De-dupe cookie YKR2OT26
	SepParseOutput spo;
	try {
		spo = try_parse_sep (
			sep_bytes, 
			config.enable_require_config_signature,
			cloud_config.nonces,
			config.serial_number,
			state.get_machine_id ().toStdString ()
		);
	}
	catch (exception & e) {
		cerr << "Can't apply cloud config: " << e.what () << endl;
		return false;
	}
	
	cerr << "Configs verified, saving to files and reloading." << endl;

	apply_singleton_configs(spo.alert_watch, config, logger);
	
	if (! save_cloud_config (sep_bytes, spo)) {
		return false;
	}
	
	reload_alertwatch_config (config, initial_config, logger);
	tick_system_control (); // Refresh timezone, TLS certs, other system stuff
	
	// Invalidate all extant nonces
	cloud_config.nonces.invalidate_all ();
	
	if (spo.restart_virtualert) {
		// Don't start Alert from here - Only refresh () should start Alert.
		// Stop Alert and set the flag so that the next launch will count as
		// a config change launch.

		config_change_delta = true;
		stop_alert_flag.store(true);
	}
	
	return true;
}

void Watchdog::start_config_poll (const int64_t now) {
	QString url = config.config_https_endpoint;
	const auto new_nonce = cloud_config.nonces.make_new_nonce ();
	const auto hb_json = make_config_json (new_nonce);
	if (config.show_http_traffic) {
		qDebug () << hb_json;
	}

  	sendCfg(
		url.toStdString(), 
		hb_json.toStdString(), 
		config.updater_creds.toStdString(), 
		[this](const string& resp, CURLcode curl_code, int64_t http_code) {
			got_config_reply(resp, curl_code, http_code);
		}
	);
}

void Watchdog::udp_ping_config_server () {
	if (config.enable_udp_test) {
		// Test to see if the QUIC port is accessible by sending our nonce
		// to it. Someone will have to SSH into the config server and
		// watch for this.
		
		const QString config_server_ip = QString::fromUtf8 (last_config_server_ip.c_str (), last_config_server_ip.size ());
		const QHostAddress addr (config_server_ip);
		//qDebug() << "UDP test" << addr;
		
		const string nonce = make_random_nonce (12);
		
		QUdpSocket s;
		s.writeDatagram (QByteArray::fromStdString (nonce + "\n"), addr, 443);
		wifi_logger.line (io_thread, "T65ETWE3 sent UDP nonce " + nonce);
	}
}

void Watchdog::got_config_reply (const string& resp, CURLcode curl_code, int64_t http_code) {
	
	cerr << "got_config_reply, curl_code = " << curl_code << ", http_code = " << http_code << endl;
	
	const bool all_good = curl_code == 0 && http_code == 200;
	cloud_config.connected_to_acs = all_good;
	
	const auto now = alertwatch_monotonic_time ();
	
	if (all_good) {
		if (config.show_http_traffic) {
			cout << resp;
		}
		
		last_config_reply_time = now;
	}
	
	ResponseParseOutput rpo;
	try {
		rpo = try_parse_response (resp);
		// cerr << "Parsed server response" << endl;
		sshd_authorized_keys = rpo.sshd_authorized_keys;
		sshd_enable_until = rpo.sshd_enable_until;
		if (auto enable_until = sshd_enable_until) {
			// cerr << "SSH enabled until: " << *enable_until << endl;
		}
		else {
			// cerr << "SSH disabled" << endl;
		}
	}
	catch (const json::exception &) {
		
	}

	
	if (all_good && cloud_config.last_received != rpo.sep) {
		// The server is sending us something new, try to apply the change.
		
		if (config.show_config_debug) {
			qDebug() << "Received new cloud config, verifying...";
		}
		
		// If the config cannot be applied, we won't try again, because the
		// bytes are still the same. So a config that fails to propagate, will
		// have to be re-signed and re-sent.
		
		if (apply_cloud_config (rpo.sep)) {
			// DRY, cookie HHKOJP3N
			
			cloud_config.last_applied = rpo.sep;
			cloud_config.last_applied_hash = config_hash (cloud_config.last_applied);
			last_status.set (EStatusField::CloudConfigLastApplied, cloud_config.last_applied_hash);
			usb_monitor.log("PEM57OEO AW-config settings and VA-dynamic-settings update complete from ACS");
		}
		
		cloud_config.last_received = rpo.sep;
		cloud_config.last_received_hash = config_hash (cloud_config.last_received);
		last_status.set (EStatusField::CloudConfigLastReceived, cloud_config.last_received_hash);
	}
	else {
		if (config.show_config_debug) {
			qDebug() << "Config endpoint all good?" << all_good;
		}
	}
	
	char * server_ip = nullptr;
	if (config_curl.curl ().get <char *> (CURLINFO_PRIMARY_IP, &server_ip)) {
		const bool send_startup_ping = last_config_server_ip.empty ();
		last_config_server_ip = server_ip;
		if (send_startup_ping) {
			udp_ping_config_server ();
		}
	}
	
	// cerr << "Tick dropbear from config reply" << endl;
	tick_dropbear ();
	
	tick_system_control ();
}

void Watchdog::tick_system_control ()
{
	if (! config.local_timezone.isEmpty ()) {
		// Felt wrong to call it "success", considering that on Persee 1
		// it will succeed but basically do nothing at all
		
		const auto rc = timezone_setter.set (logger, config.local_timezone);
		switch (rc) {
			case VirtuSense::TimeZone::SetResult::DidOurBest:
				logger.write_line ("JWVR66FL Did our best to set timezone");
				break;
			case VirtuSense::TimeZone::SetResult::Failed:
				if (timezone_setter.failure_count <= 3) {
					logger.write_line ("NQPCIUWH Failed to set timezone (will log this 3 times)");
				}
				break;
			case VirtuSense::TimeZone::SetResult::DidNothing:
				// Pass.
				break;
		}
	}
	error_codes.cert_install_failed = ! cert_installer.tick (logger, config.trust_certs);
}

// This function is mainly used for USB-updater to sync aw-config settings and va-dynamic-settings from ACS
// It will potentially modify "alert_watch_persistent/cloud_config.json"
void Watchdog::got_mock_usb_config_reply (const QString & mock_acs_reply_str) {
	ResponseParseOutput rpo;
	try {
		rpo = try_parse_response(mock_acs_reply_str.toStdString());
		sshd_authorized_keys = rpo.sshd_authorized_keys;
		sshd_enable_until = rpo.sshd_enable_until;
		auto enable_until = sshd_enable_until;
	} catch (const exception & e) {
		cerr << "Something went wrong getting ResponseParseOutput from USB: " << e.what() << endl;
		usb_monitor.settings_update_status = USBUpdaterStatus::Failed;
		usb_monitor.log("QW2DUUSR Settings update failed. Something went wrong getting ResponseParseOutput from USB");
		return;
	}

	// If there is coonection to server OR if the settings are the same, No need to update, just return
	if (cloud_config.connected_to_acs || cloud_config.last_received == rpo.sep) {
		usb_monitor.settings_update_status = USBUpdaterStatus::Ignored;
		usb_monitor.log("BKKEBMED Ignored AW and VA settings update from USB");
		return;
	}

	qDebug() << "Received new cloud config from USB";

	// If the config cannot be applied, we won't try again, because the
	// bytes are still the same. So a config that fails to propagate, will
	// have to be re-signed and re-sent.

	if (apply_cloud_config(rpo.sep)) {
		// DRY, cookie HHKOJP3N
		cloud_config.last_applied = rpo.sep;
		cloud_config.last_applied_hash = config_hash(cloud_config.last_applied);
		last_status.set(EStatusField::CloudConfigLastApplied, cloud_config.last_applied_hash);

		usb_monitor.settings_update_status = USBUpdaterStatus::Succeed;
		usb_monitor.log("XEUN7BUU AW-config settings and VA-dynamic-settings update from USB complete");
	} else {
		usb_monitor.settings_update_status = USBUpdaterStatus::Failed;
		usb_monitor.log("6PIPD4IH AW-config settings and VA-dynamic-settings update from USB failed to apply");
	}

	cloud_config.last_received = rpo.sep;
	cloud_config.last_received_hash = config_hash(cloud_config.last_received);
	last_status.set(EStatusField::CloudConfigLastReceived, cloud_config.last_received_hash);
}

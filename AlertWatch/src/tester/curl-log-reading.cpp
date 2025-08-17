#include "tester/curl-log-reading.h"

#include <QDebug>
#include <QFile>
#include <QTextStream>

#include "base64.h"
#include "json.hpp"
#include "rapidxml.hpp"

#include "tester/qstring-conversions.h"

using nlohmann::json;
using namespace rapidxml;
using namespace std;

string get_xml_base64_string (const json & parsedBody, const string & action) {
	if (action == "alert") {
		// The alerts have a typo, the X in xmlstring is capitalized
		return parsedBody ["Params"]["Xmlstring"];
	}
	else if (action == "Action_fake") {
		return "";
	}
	else {
		return parsedBody ["Params"]["xmlstring"];
	}
}

struct ParseResult {
	XmlParams params;
	string action;
};

ParseResult parsed_xml_from_body (const QString & body) {
	const auto parsedBody = json::parse (body.toStdString ());
	const auto action = parsedBody ["Action"];
	if (! action.is_string ()) {
		throw logic_error ("JSON Action should be a string");
	}
	
	const auto encoded = get_xml_base64_string (parsedBody, action);
	string decoded;
	Base64::Decode (encoded, &decoded);
	
	xml_document <> doc;
	doc.parse <0> (&decoded [0]);
	
	XmlParams params;

	const auto root_node = doc.first_node (string (action).c_str ());
	if (root_node == nullptr) {
		ParseResult result;
		result.action = string (action);
		return result;
	}
	
	for (int i = 0; i < (int)XmlParamName::COUNT; i++) {
		const auto attr = root_node->first_attribute (xmlParamDescs [i].c_str ());
		if (attr != nullptr) {
			params.p [i] = attr->value ();
		}
	}
	
	ParseResult result;
	result.params = params;
	result.action = string (action);
	
	return result;
}

CurlRequest::CurlRequest (): 
	oniTimestamp (0),
	body (),
	parsedXml ()
{}

CurlRequest::CurlRequest (int64_t ts, QString b, const XmlParams p, const string & a):
	oniTimestamp (ts),
	body (b),
	parsedXml (p),
	action (a)
{}

bool CurlRequest::should_ignore () const {
	if (action == "Action_fake") {
		return true;
	}
	
	if (action == "keyboard_event" && parsedXml.p [(int)XmlParamName::EventStatus] == "monitoring") {
		return true;
	}
	
	if (action == "other_event" && parsedXml.p [(int)XmlParamName::EventStatus] == "secondPerson") {
		return true;
	}
	
	return false;
}

CurlRequest CurlRequest::create (int64_t ts, QString b) {
	const auto pr = parsed_xml_from_body (b);
	return CurlRequest (ts, b, pr.params, pr.action);
}

int64_t CurlRequest::time_diff (const CurlRequest & expected, const CurlRequest & actual) {
	return actual.oniTimestamp - expected.oniTimestamp;
}

// A bunch of tests I'm not using right now
void test_curl_request () {
	if (true) {
		const auto req = CurlRequest::create (0, "{\"Action\":\"Action_fake\",\"Params\":\"warming up curl\"}");
		const auto params = req.parsedXml;
		
		Q_ASSERT (params.p [(int)XmlParamName::SerialNumber] == "");
		Q_ASSERT (params.p [(int)XmlParamName::AlertType] == "");
		Q_ASSERT (params.p [(int)XmlParamName::EventStatus] == "");
		Q_ASSERT (params.p [(int)XmlParamName::RiskLevel] == "");
	}
	
	if (true) {
		const auto req = CurlRequest::create (0, "{\"Action\":\"keyboard_event\",\"Params\":{\"xmlstring\":\"PGtleWJvYXJkX2V2ZW50IHRpbWU9IjIwMTktMDgtMDkgMTE6MzY6MzYiIGVwb2NoX21zPSIxNTY1MzY4NTk2MDA1IiBldmVudF9zdGF0dXM9Im9mZiIgc2VyaWFsTnVtYmVyPSIwMDAwMDAyMCIvPgo=\"}}");
		const auto params = req.parsedXml;
		
		Q_ASSERT (params.p [(int)XmlParamName::SerialNumber] == "00000020");
		Q_ASSERT (params.p [(int)XmlParamName::AlertType] == "");
		Q_ASSERT (params.p [(int)XmlParamName::EventStatus] == "off");
		Q_ASSERT (params.p [(int)XmlParamName::RiskLevel] == "");
	}
	
	if (true) {
		const auto req = CurlRequest::create (0, "{\"Action\":\"alert\",\"Params\":{\"Xmlstring\":\"PGFsZXJ0IHRpbWU9IjIwMTlfMDhfMDktMTE6Mzc6NDYiIGVwb2NoX21zPSIxNTY1MzY4NjY2MjIyIiBhbGVydFR5cGU9ImdvdE91dHNpZGVCZWQiIHJpc2tMZXZlbD0ibG93UmlzayIgc2VyaWFsTnVtYmVyPSIwMDAwMDAyMCIvPgo=\",\"imagestring\":\"\"}}");
		const auto params = req.parsedXml;
		
		Q_ASSERT (params.p [(int)XmlParamName::SerialNumber] == "00000020");
		Q_ASSERT (params.p [(int)XmlParamName::AlertType] == "gotOutsideBed");
		Q_ASSERT (params.p [(int)XmlParamName::EventStatus] == "");
		Q_ASSERT (params.p [(int)XmlParamName::RiskLevel] == "lowRisk");
	}
}

// Ignoring responses for now

LogParseResult sync_curl_requests (const QString & curlLogFn, const QString & timingLogFn) {
	QFile curlFile (curlLogFn);
	QFile timingFile (timingLogFn);
	
	curlFile.open (QFile::ReadOnly);
	timingFile.open (QFile::ReadOnly);
	
	QTextStream curlStream (&curlFile);
	QTextStream timingStream (&timingFile);
	
	LogParseResult result;
	auto & requests = result.requests;
	
	int64_t lastTimingOni = 0;
	//int64_t lastTimingMonotonic = 0;
	int32_t frame_count = 0;
	
	// This probably has some logic errors in it
	while (true) {
		const auto curlLine = curlStream.readLine ();
		if (curlLine.isNull ()) {
			break;
		}
		
		const auto curlColumns = curlLine.split (", ");
		const auto curlBody = curlLine.section (", ", 4);
		
		if (curlColumns.size () < 4) {
			// There's some bogus stuff in the curl log CSV
			//qDebug() << "Not enough columns in curl log CSV";
			continue;
		}
		// There's an issue here that the JSON body will have extra commas that
		// mess up the CSV. I'm not sure how we could deal with that. More base64?
		
		// Ignore responses
		if (curlColumns [1] != "Request") {
			continue;
		}
		
		const int64_t curlMonotonic = curlColumns [3].toLongLong ();
		
		while (true) {
			const auto timingLine = timingStream.readLine ();
			if (timingLine.isNull ()) {
				qDebug() << "Curl event unmatched because we ran out of timing log. (Not critical)";
				break;
			}
			
			const auto timingColumns = timingLine.split (", ");
			
			if (timingColumns.size () < 2) {
				qDebug() << "Not enough columns in timing log CSV";
				break;
			}
			
			const int64_t timingMonotonic = timingColumns [0].toLongLong ();
			const int64_t timingOni = timingColumns [1].toLongLong ();
			
			const bool passedCurl = timingMonotonic > curlMonotonic;
			if (passedCurl) {
				requests.push_back (CurlRequest::create (lastTimingOni, curlBody));
			}
			
			lastTimingOni = timingOni;
			//lastTimingMonotonic = timingMonotonic;
			frame_count += 1;
			
			if (passedCurl) {
				break;
			}
		}
	}
	
	return result;
}

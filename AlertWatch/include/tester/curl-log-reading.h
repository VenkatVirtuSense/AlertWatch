#pragma once

#include <string>
#include <vector>

#include <QString>

enum class CurlCompareResultCode {
	Equal = 0,
	TimestampMismatch,
	ActionMismatch,
	XmlSerialNumberMismatch,
	XmlAlertTypeMismatch,
	XmlEventStatusMismatch,
	XmlRiskLevelMismatch,
};

const std::string curlCompareResultDescs [] = {
	"Equal",
	"TimestampMismatch",
	"ActionMismatch",
	"XmlSerialNumberMismatch",
	"XmlAlertTypeMismatch",
	"XmlEventStatusMismatch",
	"XmlRiskLevelMismatch",
};

struct CurlCompareResult {
	CurlCompareResultCode code;
	std::string desc;
};

enum class XmlParamName {
	SerialNumber = 0,
	AlertType,
	EventStatus,
	RiskLevel,
	COUNT,
};

const std::string xmlParamDescs [] = {
	"serialNumber",
	"alertType",
	"event_status",
	"riskLevel",
};

// rapidxml is difficult to work with so I'm 
// just gonna copy out everything from the XML.
// Unused params will be empty.

struct XmlParams {
	std::string p [(int)XmlParamName::COUNT];
};

struct CurlRequest {
	const int64_t oniTimestamp;
	// Unused for now
	const QString body;
	XmlParams parsedXml;
	std::string action;
	
	CurlRequest ();
	
	bool should_ignore () const;
	
	static CurlRequest create (int64_t ts, QString b);
	static int64_t time_diff (const CurlRequest & expected, const CurlRequest & actual);
	
private:
	CurlRequest (int64_t ts, QString b, const XmlParams p, const std::string & a);
};

struct LogParseResult {
	std::vector <CurlRequest> requests;
};

LogParseResult sync_curl_requests (const QString & curlLogFn, const QString & timingLogFn);

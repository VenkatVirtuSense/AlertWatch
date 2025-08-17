#pragma once

#include <QByteArray>
#include <QObject>

// From the qtcurl project, which integrates
// curl with the Qt event loop
#include "CurlEasy.h"
#include "CurlMulti.h"

#include "timeout.h"

// A specialized Timeout struct for qtcurl network requests

class TimeoutCurl: public QObject {
	Q_OBJECT
public:
	QByteArray reply_buffer;
	int curl_code;
	int http_code;
	
	TimeoutCurl (int64_t timeout, int64_t interval, QObject * parent = nullptr);
	
	// Only returns Pass or Start, never Restart
	ETimeoutActions decide (int64_t now);
	CurlEasy & curl ();
	bool running () const;
	
signals:
	void finished (int64_t curl_code, int64_t http_code);
	
private:
	Timeout t;
	CurlEasy curl_handle;
	
	void curl_finished (CURLcode rc);
};

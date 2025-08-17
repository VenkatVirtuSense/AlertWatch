#pragma once

#include <QObject>

#include <curl/curl.h>
#include "CurlEasy.h"

class NetworkTest: public QObject {
	Q_OBJECT
public:
	explicit NetworkTest ();
	
signals:
	
public slots:
	void tick ();
	
protected slots:
	void got_reply (CURLcode result);
	
private:
	CurlEasy curl_handle;
	int wait_count;
};

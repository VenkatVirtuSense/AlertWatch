#include "network-test/network-test.h"

#include <QDebug>

NetworkTest::NetworkTest (): QObject (nullptr),
	wait_count (0)
{
	connect (&curl_handle, &CurlEasy::done, this, &NetworkTest::got_reply);
}

size_t write_callback (char * ptr, size_t, size_t nmemb, void *)
{
	return nmemb;
}

void NetworkTest::tick () {
	if (curl_handle.isRunning ()) {
		wait_count += 1;
		
		if (wait_count >= 5) {
			qDebug() << "Abort";
			
			curl_handle.abort ();
		}
		else {
			qDebug() << "Wait";
		}
	}
	
	if (! curl_handle.isRunning ()) {
		qDebug() << "Start";
		
		curl_handle.set (CURLOPT_URL, "https://example.com");
		curl_handle.set (CURLOPT_WRITEFUNCTION, write_callback);
		
		curl_handle.perform ();
		wait_count = 0;
	}
}

void NetworkTest::got_reply (CURLcode result) {
	qDebug() << "Reply" << result;
	
	wait_count = 0;
}

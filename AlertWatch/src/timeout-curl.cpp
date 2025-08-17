#include "timeout-curl.h"

TimeoutCurl::TimeoutCurl (
	int64_t timeout_arg, 
	int64_t interval_arg, 
	QObject * parent
):
	QObject (parent),
	reply_buffer (),
	curl_code (-1),
	http_code (-1),
	t (timeout_arg, interval_arg),
	curl_handle ()
{
	connect (&curl_handle, &CurlEasy::done, this, &TimeoutCurl::curl_finished);
}

ETimeoutActions TimeoutCurl::decide (int64_t now) {
	const auto timeout_action = t.decide (now, running ());
	
	switch (timeout_action) {
		case ETimeoutActions::Pass:
			return ETimeoutActions::Pass;
		case ETimeoutActions::Start:
			return ETimeoutActions::Start;
		case ETimeoutActions::Restart:
			// Handle stopping by ourselves
			curl_handle.abort ();
			return ETimeoutActions::Start;
	}
	
	return ETimeoutActions::Pass;
}

CurlEasy & TimeoutCurl::curl () {
	return curl_handle;
}

bool TimeoutCurl::running () const {
	return curl_handle.isRunning ();
}

void TimeoutCurl::curl_finished (CURLcode rc) {
	http_code = curl_handle.get <int64_t> (CURLINFO_RESPONSE_CODE);
	curl_code = rc;
	
	emit finished (rc, http_code);
}

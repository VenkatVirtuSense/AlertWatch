#pragma once

#include <optional>

#include <QObject>

#include "CurlEasy.h"

struct CurlEasy;
struct WatchdogConfig;

namespace PingServer {
	using namespace std;
	
	void config_server_setup (
		CurlEasy & h,
		const WatchdogConfig & config
	);
	
	void main_server_setup (
		CurlEasy & h,
		const char * url,
		bool enable_heartbeat_method_get
	);
	
	class PingServerObject: public QObject {
		Q_OBJECT
	public:
		CurlEasy config_server_h;
		CurlEasy main_server_h;
		
		explicit PingServerObject ();
		
	public slots:
		void start_requests ();
		void config_ping_done (CURLcode);
		void main_ping_done (CURLcode);
		void timeout ();
		
	protected:
		optional <CURLcode> config_curl_code;
		optional <CURLcode> main_curl_code;
		
		void refresh ();
	};
}

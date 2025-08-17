#include "ping-server.h"

#include <iostream>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QStringList>
#include <QThread>
#include <QTimer>

#include "CurlEasy.h"

#include "utils.h"
#include "watchdog-config.h"

// This stuff is called by QRS to check the Wi-Fi before committing the
// Wi-Fi credentials to disk.

namespace PingServer {
	using namespace std;
	
	size_t null_write_callback (char * ptr, size_t size, size_t nmemb, void * userdata) {
		return size * nmemb;
	}
	
	void config_server_setup (
		CurlEasy & h,
		const WatchdogConfig & config
	) {
		h.set (CURLOPT_CAINFO, "installed-version/AlertWatch/cacert.pem");
		h.set (CURLOPT_USERPWD, config.updater_creds);
		h.set (CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
	}
	
	void main_server_setup (
		CurlEasy & h,
		const char * url,
		bool enable_heartbeat_method_get
	) {
		h.setHttpHeaderRaw ("Content-Type", "application/json");
		h.set (CURLOPT_CAINFO, "installed-version/Alert/cacert.pem");
		h.setHttpHeaderRaw ("cache-control", "no-cache");
		
		if (! enable_heartbeat_method_get) {
			h.set (CURLOPT_POST, 1);
		}
		
		h.set (CURLOPT_URL, url);
		h.set (CURLOPT_SSLVERSION, CURL_SSLVERSION_TLSv1_2);
	}
	
	PingServerObject::PingServerObject (): QObject (nullptr) {}
	
	void PingServerObject::start_requests () {
		cerr << "Starting requests..." << endl;
		
		QObject::connect (&config_server_h, SIGNAL (done (CURLcode)), this, SLOT (config_ping_done (CURLcode)));
		QObject::connect (&main_server_h,   SIGNAL (done (CURLcode)), this, SLOT (main_ping_done (CURLcode)));
		
		config_server_h.perform ();
		main_server_h.perform ();
	}
	
	void PingServerObject::config_ping_done (CURLcode x) {
		config_curl_code = x;
		if (x != CURLE_OK) {
			cerr << "curl error while pinging config server: " << (int32_t)x << endl;
			QCoreApplication::exit (1);
		}
		else {
			cerr << "Got config server ping" << endl;
		}
		
		refresh ();
	}
	
	void PingServerObject::main_ping_done (CURLcode x) {
		main_curl_code = x;
		if (x != CURLE_OK) {
			cerr << "curl error while pinging main server: " << (int32_t)x << endl;
			QCoreApplication::exit (1);
		}
		else {
			cerr << "Got main server ping" << endl;
		}
		
		refresh ();
	}
	
	void PingServerObject::timeout () {
		cerr << "Timeout" << endl;
		QCoreApplication::exit (1);
	}
	
	void PingServerObject::refresh () {
		if (config_curl_code.has_value () && main_curl_code.has_value ()) {
			QCoreApplication::exit (0);
		}
	}
	
	int run (const QStringList & args) {
		int argc = 0;
		char * argv [] = {};
		QCoreApplication a (argc, argv);

		auto initial_config = load_initial_config(nullptr);
		if (! initial_config) {
			return 1;
		}
		auto iconfig = std::move (*initial_config);

		auto config_opt = load_config (nullptr, iconfig);
		if (! config_opt) {
			return 1;
		}
		auto config = std::move (*config_opt);
		
		PingServerObject pso;
		
		config_server_setup (pso.config_server_h, config);
		pso.config_server_h.set (CURLOPT_URL, "https://poach-decor-relay.vstalert-update.com/prod/config-endpoint/hello");
		pso.config_server_h.set (CURLOPT_WRITEFUNCTION, null_write_callback);
		
		const auto endpoint_bytes = config.heartbeat_https_endpoint.toUtf8 ();
		main_server_setup (pso.main_server_h, endpoint_bytes.constData (), config.enable_heartbeat_method_get);
		pso.main_server_h.set (CURLOPT_POSTFIELDSIZE, 0);
		pso.main_server_h.set (CURLOPT_WRITEFUNCTION, null_write_callback);
		
		if (date_is_wrong (config)) {
			// On Persees, there's no RTC battery, so they often boot up in 2016.
			// In this case, make a small exception and don't verify the TLS certs.
			// That way we can run the QR scanner and connect to WiFi without having NTP working.
			
			pso.config_server_h.set (CURLOPT_SSL_VERIFYPEER, 0);
			pso.main_server_h.set (CURLOPT_SSL_VERIFYPEER, 0);
		}
		
		QTimer t;
		t.setInterval (10000);
		
		QObject::connect (&t, SIGNAL (timeout ()), &pso, SLOT (timeout ()));
		
		// There's got to be an easier way to do this
		QMetaObject::invokeMethod (&pso, "start_requests", Qt::QueuedConnection);
		
		t.start ();
		
		return a.exec ();
	}
}

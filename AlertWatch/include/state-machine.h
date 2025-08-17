#pragma once

#include <stdint.h>
#include <string>
#include "platform.h"



struct ProcessIntendedState {
	bool start_idem = false;
	bool stop_idem = false;
	
	static ProcessIntendedState from_bool (bool);
	static ProcessIntendedState from_start_stop (bool, bool);
	
	static ProcessIntendedState keep ();
	static ProcessIntendedState start ();
	static ProcessIntendedState stop ();
};

struct ChromiumIntendedState {
	ProcessIntendedState state;
	std::string url;
	
	bool operator == (const ChromiumIntendedState & o) const;
	
	std::string pretty_print () const;
};

namespace Decision {
	using namespace std;
	
	struct Input2 {
		bool running_chromium = false;
		bool running_qr_scanner = false;
		bool running_sensor_reset = false;
		bool running_virtualert = false;
		bool running_wifi = false;
		
		bool sensor_is_ready = false;
		bool server_command = false;
		bool server_video_command = false;
		bool try_connect_wifi = false;
		bool enable_qrs = true;
		
		// True if any WiFi networks are configured, even if they're from
		// wifi.json and not the QR scanner
		bool wifi_configured = false;
		bool have_ethernet_ip = false;
		//System Platform
		Platform::Platform system_platform = Platform::get(); 
	};
	
	string to_desc (const Input2 &);
	string to_fixed_code (const Input2 &);
	
	struct Output2 {
		// The decision function generated an invalid output, detected it,
		// and instead returned this output as a fail-safe.
		bool decision_failed = false;
		
		// This state should be unreachable. An invariant has been violated and
		// the system may not be able to recover. We'll try to fix it, but
		// it should at least be logged as "This shouldn't happen"
		bool invalid_input = false;
		
		bool run_chromium = false;
		bool run_virtualert = false;
		bool run_wifi = false;
		bool start_qr_scanner = false;
		bool start_sensor_reset = false;
		ProcessIntendedState qr_scanner;
	};
	
	string to_desc (const Output2 &);
	string to_fixed_code (const Output2 &);
	
	Output2 decide_3 (const Input2 & i);
	
	int test ();
	
	// This does something for golden snapshot testing
	int print_actual_snapshot ();
}

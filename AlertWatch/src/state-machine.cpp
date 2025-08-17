#include "state-machine.h"

#include <functional>
#include <iostream>
#include <vector>

#include "watchdog-config.h"

#include <sstream>

using namespace std;

ProcessIntendedState ProcessIntendedState::from_bool (bool b) {
	ProcessIntendedState x;
	
	if (b) {
		x.start_idem = true;
		x.stop_idem = false;
	}
	else {
		x.start_idem = false;
		x.stop_idem = true;
	}
	
	return x;
}

ProcessIntendedState ProcessIntendedState::from_start_stop (bool start, bool stop) {
	ProcessIntendedState x;
	
	x.start_idem = start;
	x.stop_idem = stop;
	
	return x;
}

ProcessIntendedState ProcessIntendedState::keep () {
	ProcessIntendedState x;
	x.start_idem = false;
	x.stop_idem = false;
	return x;
}

ProcessIntendedState ProcessIntendedState::start () {
	ProcessIntendedState x;
	x.start_idem = true;
	x.stop_idem = false;
	return x;
}

ProcessIntendedState ProcessIntendedState::stop () {
	ProcessIntendedState x;
	x.start_idem = false;
	x.stop_idem = true;
	return x;
}

ostream & operator << (ostream & os, const ProcessIntendedState & x) {
	if (! x.start_idem && ! x.stop_idem) {
		return os << "Keep";
	}
	else if (x.start_idem && ! x.stop_idem) {
		return os << "Start";
	}
	else if (! x.start_idem && x.stop_idem) {
		return os << "Stop";
	}
	
	return os << "Invalid";
}

bool ChromiumIntendedState::operator == (const ChromiumIntendedState & o) const {
	return pretty_print () == o.pretty_print ();
}




ostream & operator << (ostream & s, const ChromiumIntendedState & x) {
	s << "{ ";
	
	s << "state = " << x.state << ", ";

	s << "url = \"" << x.url << "\", ";
	
	s << " }";
	return s;
}

string ChromiumIntendedState::pretty_print () const {
	stringstream s;
	s << *this;
	
	return s.str ();
}

namespace Decision {
	struct BitfieldIota {
		BitfieldIota (uint64_t x): x (x) {}
		
		bool take () {
			const bool b = (x & 0x1) == 0x1;
			x = (x >> 1);
			return b;
		}
		
	private:
		uint64_t x;
	};
	
	struct ResourceUsers {
		bool chromium_video_call = false;
		bool qr_scanner = false;
		bool sensor_reset = false;
		bool virtualert = false;
		bool wifi = false;
	};
	
	/// Something that will want exclusive control of the Kinect / Persee
	
	enum class CamUser {
		None,
		QrScanner,
		SensorReset,
		VirtuAlert,
	};
	
	/// Something that will want to read from the video loopback
	
	enum class VlbUser {
		None,
		ChromiumVideoCall,
	};
	
	/// Something that will want exclusive control of changing WiFi networks
	
	enum class WifiUser {
		None,
		QrScanner,
		Wifi,
	};
	
	struct ResourceInterlock {
		CamUser camera = CamUser::None;
		VlbUser vlb    = VlbUser::None;
		WifiUser wifi  = WifiUser::None;
	};
	
	struct Resources {
		bool camera_ready = false;
		bool vlb_ready = false;
	};
	
	ResourceInterlock resource_interlock (
		const Resources resources,
		const ResourceUsers running,
		const ResourceUsers wants
	) {
		// Check for conflicts
		uint8_t cam_users = 0;
		uint8_t vlb_users = 0;
		uint8_t wifi_users = 0;
		
		if (running.chromium_video_call) {
			vlb_users += 1;
		}
		if (running.qr_scanner) {
			cam_users += 1;
			wifi_users += 1;
		}
		if (running.sensor_reset) {
			cam_users += 1;
		}
		if (running.virtualert) {
			cam_users += 1;
		}
		if (running.wifi) {
			wifi_users += 1;
		}
		
		if (cam_users > 1 || vlb_users > 1 || wifi_users > 1) {
			// Something invalid happened - Stop everything and hope it can be fixed.
			return ResourceInterlock ();
		}
		
		// Sanity checks
		
		if (resources.vlb_ready && ! running.virtualert) {
			// VLB can't be ready if VA is not running.
			return ResourceInterlock ();
		}
		if (resources.camera_ready && running.sensor_reset) {
			// Camera can't be ready if sensor reset is running.
			return ResourceInterlock ();
		}
		
		ResourceInterlock ri;
		
		// If VirtuAlert is already running, it has priority to keep using
		// the camera.
		
		if (running.virtualert) {
			ri.camera = CamUser::VirtuAlert;
		}
		
		
		
		return ri;
	}
	
	uint8_t count_camera_users (const Input2 & i) {
		uint8_t x = 0;
		
		if (i.running_qr_scanner) {
			x += 1;
		}
		
		if (i.running_sensor_reset) {
			x += 1;
		}
		
		if (i.running_virtualert) {
			x += 1;
		}
		
		return x;
	}
	
	uint8_t count_wifi_users (const Input2 & i) {
		uint8_t x = 0;
		
		if (i.running_qr_scanner) {
			x += 1;
		}
		
		if (i.running_wifi) {
			x += 1;
		}
		
		return x;
	}
	
	// "Invalid" means that AlertWatch did something completely wrong,
	// or the system failed in a way that we couldn't anticipate.
	// If Chromium is running and VirtuAlert is not, that is no longer
	// considered invalid, because it is a kind of failure we can
	// anticipate. It is merely a state that we can only enter by accident.
	// (By VirtuAlert crashing)
	
	bool invalid (const Input2 & i) {
		
		const uint8_t camera_users = count_camera_users (i);
		const uint8_t wifi_users = count_wifi_users (i);
		
		if (camera_users > 1) {
			return true;
		}
		
		if (wifi_users > 1) {
			return true;
		}
		
		return false;
	}
	
	uint8_t count_camera_users (const Output2 & o) {
		uint8_t x = 0;
		
		if (o.start_qr_scanner) {
			x += 1;
		}
		
		if (o.run_virtualert) {
			x += 1;
		}
		
		if (o.start_sensor_reset) {
			x += 1;
		}
		
		return x;
	}
	
	uint8_t count_wifi_users (const Output2 & o) {
		uint8_t x = 0;
		
		if (o.start_qr_scanner) {
			x += 1;
		}
		
		if (o.run_wifi) {
			x += 1;
		}
		
		return x;
	}
	
	bool invalid (const Output2 & o) {
		if (count_camera_users (o) > 1) {
			return true;
		}
		
		if (count_wifi_users (o) > 1) {
			return true;
		}
		
		return false;
	}
	
	uint8_t count_camera_users (const Input2 & i, const Output2 & o) {
		uint8_t x = 0;
		
		if (i.running_qr_scanner || o.start_qr_scanner) {
			x += 1;
		}
		
		if (i.running_sensor_reset || o.start_sensor_reset) {
			x += 1;
		}
		
		if (i.running_virtualert || o.run_virtualert) {
			x += 1;
		}
		
		return x;
	}
	
	uint8_t count_wifi_users (const Input2 & i, const Output2 & o) {
		uint8_t x = 0;
		
		if (i.running_qr_scanner || o.start_qr_scanner) {
			x += 1;
		}
		
		if (i.running_wifi || o.run_wifi) {
			x += 1;
		}
		
		return x;
	}
	
	bool invalid (const Input2 & i, const Output2 & o) {
		if (count_camera_users (i, o) > 1) {
			return true;
		}
		
		if (count_wifi_users (i, o) > 1) {
			return true;
		}
		
		return false;
	}
	
	string to_desc (const Input2 & x) {
		string s;
		
		if (x.try_connect_wifi) {
			s = "Connecting WiFi";
		}
		else if (x.server_video_command) {
			s = "Server: Call";
		}
		else if (x.server_command) {
			s = "Server: VirtuAlert";
		}
		else {
			s = "Server: Off";
		}
		
		if (x.running_sensor_reset) {
			s += ", resetting sensor";
		}
		else if (x.running_chromium) {
			s += ", Chromium running";
		}
		else if (x.running_virtualert) {
			s += ", VirtuAlert running";
		}
		else if (x.running_qr_scanner) {
			s += ", QR scanner running";
		}
		else {
			s += ", all off";
		}
		
		if (invalid (x)) {
			s += ", INVALID";
		}
		
		return s;
	}
	
	string to_fixed_code (const Input2 & x) {
		string s ("0000 00000 0");
		size_t i = 0;
		
		s [i] = x.sensor_is_ready      ? 'S' : '-';
		i++;
		s [i] = x.server_command       ? 'V' : '-';
		i++;
		s [i] = x.server_video_command ? 'C' : '-';
		i++;
		s [i] = x.try_connect_wifi     ? 'W' : '-';
		i++;
		
		i++;
		
		s [i] = x.running_chromium     ? 'C' : '-';
		i++;
		s [i] = x.running_qr_scanner   ? 'Q' : '-';
		i++;
		s [i] = x.running_sensor_reset ? 'S' : '-';
		i++;
		s [i] = x.running_virtualert   ? 'V' : '-';
		i++;
		s [i] = x.running_wifi         ? 'W' : '-';
		i++;
		
		i++;
		
		s [i] = x.have_ethernet_ip     ? 'E' : '-';
		i++;
		
		return s;
	}
	
	string to_desc (const Output2 & x) {
		if (invalid (x)) {
			return "Invalid state";
		}
		else if (x.run_chromium) {
			return "Chromium on";
		}
		else if (x.start_sensor_reset) {
			return "Resetting sensor";
		}
		else if (x.run_virtualert) {
			return "VirtuAlert on";
		}
		else if (x.qr_scanner.start_idem) {
			return "QR scanner start";
		}
		else if (x.qr_scanner.stop_idem) {
			return "QR scanner stop";
		}
		else {
			return "All off";
		}
		
		return "Impossible";
	}
	
	string to_fixed_code (const Output2 & x) {
		string s ("00 00000");
		size_t i = 0;
		
		s [i] = x.decision_failed ? 'F' : '-';
		i++;
		s [i] = x.invalid_input   ? 'I' : '-';
		i++;
		
		i++;
		
		s [i] = x.run_chromium       ? 'C' : '-';
		i++;
		s [i] = '-';
		s [i] = x.qr_scanner.start_idem   ? 'Q' : s [i];
		s [i] = x.qr_scanner.stop_idem    ? 'q' : s [i];
		i++;
		s [i] = x.start_sensor_reset ? 'S' : '-';
		i++;
		s [i] = x.run_virtualert     ? 'V' : '-';
		i++;
		s [i] = x.run_wifi           ? 'W' : '-';
		i++;
		
		return s;
	}
	
	Output2 decide_3 (const Input2 & i) {
		// Look at this. It's a work of modern art. Almost entirely const.
		// You can see how it was perfect Rust code in my head that was typed
		// into perfect C++ code on the screen.
		// This is the gauge block against which all my other works, past
		// and future, shall be measured.
		// People will ask "Who was Trisha?" and the answer will be,
		// "Trisha wrote `decide_3`."
		
		if (invalid (i)) {
			Output2 o;
			o.invalid_input = true;
			return o;
		}
		
		// The input state is valid, which means it's okay for whatever
		// is happening, to continue happening.

		// Decide between keeping and stopping processes that are already running
		
		// Sensor reset cannot be stopped, so we skip keep_sensor_reset
		const bool keep_virtualert = i.running_virtualert && i.server_command;
		//If we run VA on Persee, we just need the server_video_command to set up the Video Calling
		const bool keep_chromium = (i.running_chromium && keep_virtualert && i.server_video_command ) || ( i.server_video_command && i.system_platform == Platform::Platform::Persee);
		const bool keep_wifi = i.running_wifi && i.try_connect_wifi;
	
		const bool camera_free = count_camera_users (i) == 0;
		const bool wifi_free = count_wifi_users (i) == 0;
		//
		// Decide whether to start processes, but allow conflicts
		//If we run VA on Persee, we just need the server_video_command to set up the Video Calling
		const bool want_chromium = (keep_virtualert && i.server_video_command )||( i.server_video_command && i.system_platform == Platform::Platform::Persee );
		const bool want_qrs = camera_free && wifi_free && i.try_connect_wifi && ! i.wifi_configured && ! i.have_ethernet_ip && i.enable_qrs;
		const bool want_sensor_reset = camera_free && ! i.sensor_is_ready && i.server_command;
		const bool want_virtualert = camera_free && i.sensor_is_ready && i.server_command;
		const bool want_wifi = wifi_free && i.try_connect_wifi && ! i.have_ethernet_ip;
		
		// Resolve start conflicts based on a priority DAG
		 
		const bool start_sensor_reset = want_sensor_reset;
		// SR overrides QRS
		const bool start_qrs = want_qrs && ! start_sensor_reset;
		// SR and QRS overrides VA
		const bool start_virtualert = want_virtualert && !start_qrs && ! start_sensor_reset;
		// QRS overrides W
		const bool start_wifi = want_wifi && ! start_qrs;
		const bool start_chromium = want_chromium && keep_virtualert;
		
		const bool stop_qrs = i.running_qr_scanner && i.have_ethernet_ip;
		
		// Collapse "start" and "keep" into "run"
		
		Output2 o;
		
		o.run_chromium = keep_chromium || start_chromium;
		o.run_virtualert = keep_virtualert || start_virtualert;
		o.run_wifi = keep_wifi || start_wifi;
		o.start_sensor_reset = start_sensor_reset;
		o.qr_scanner = ProcessIntendedState::from_start_stop (start_qrs, stop_qrs);
		
		if (invalid (o) || invalid (i, o)) {
			Output2 o;
			o.decision_failed = true;
			return o;
		}
		
		return o;
	}

	struct TestCaseStateMachine {
		string input_fixed;
		string expected_fixed;
	};
	
	struct Output2Testable {
		Output2 inner;
		
		Output2Testable c () const {
			auto x = *this;
			x.inner.run_chromium = true;
			return x;
		}
		
		Output2Testable qrs_start () const {
			auto x = *this;
			x.inner.qr_scanner = ProcessIntendedState::start ();
			return x;
		}
		
		Output2Testable qrs_stop () const {
			auto x = *this;
			x.inner.qr_scanner = ProcessIntendedState::stop ();
			return x;
		}
		
		Output2Testable sr () const {
			auto x = *this;
			x.inner.start_sensor_reset = true;
			return x;
		}
		
		Output2Testable va () const {
			auto x = *this;
			x.inner.run_virtualert = true;
			return x;
		}
		
		Output2Testable w () const {
			auto x = *this;
			x.inner.run_wifi = true;
			return x;
		}
	};
	
	/// Manual, non-exhaustive tests for all anticipated states
	/// Note: The "SW" state (Running sensor reset and wifi at the same time)
	/// might not be something
	
	int test_4 () {
		Input2 input;
		
		struct Step {
			string id;
			Input2 input;
			Output2 actual;
			Output2 expected;
		};
		
		vector <Step> recorded_steps;
		
		auto expect = [&] (string id, Output2Testable expected) {
			recorded_steps.push_back (Step {
				id,
				input,
				decide_3 (input),
				expected.inner,
			});
		};
		
		Output2Testable base;
		
		expect ("001", base);
		
		// QR cycle, as if we had no WiFi creds
		
		input.try_connect_wifi = true;
		expect ("002", base.qrs_start ());
		
		input.running_qr_scanner = true;
		expect ("003", base);
		
		{
			const auto save_state = input;
			
			// Side branch - If we get an Ethernet IP address while QRS is running,
			// cancel QRS.
			
			input.have_ethernet_ip = true;
			expect ("003.001", base.qrs_stop ());
			
			input.running_qr_scanner = false;
			expect ("003.002", base);
			
			input = save_state;
		}
		
		input.try_connect_wifi = false;
		input.wifi_configured = true;
		expect ("004", base);
		
		input.running_qr_scanner = false;
		expect ("005", base);
		
		{
			const auto save_state = input;
			
			// Side branch - Now that the WiFi has been configured, we'll never
			// run the QR scanner again, even if the camera is available
			
			input.try_connect_wifi = true;
			expect ("005.001", base.w ());
			
			input.running_wifi = true;
			expect ("005.002", base.w ());
			
			input.try_connect_wifi = false;
			expect ("005.003", base);
			
			input.running_wifi = false;
			expect ("005.004", base);
			
			input = save_state;
		}
		
		// Server wants VA on
		
		input.server_command = true;
		expect ("006", base.sr ());
		
		input.running_sensor_reset = true;
		expect ("007", base);
		
		input.sensor_is_ready = true;
		input.running_sensor_reset = false;
		expect ("008", base.va ());

		{
			const auto save_state = input;

			// Side branch: Internet-Less Alert
			// - No WiFi
			// - QRS is not running
			// - Sever wants VA on
			// - Camera is available (sensor_is_ready)
			// - VA is not running

			input.try_connect_wifi = true;
			input.wifi_configured = false;
			// input.have_ethernet_ip = false; // default

			// If enabled QRS
			// Result: should start QRS
			// input.enable_qrs = true; // default
			expect ("008.001", base.qrs_start ());

			// If disabled QRS
			// Result: should start VA
			input.enable_qrs = false;
			expect ("008.002", base.w ().va (). w());

			input = save_state;
		}
		
		input.running_virtualert = true;
		expect ("009", base.va ());
		
		{
			const auto save_state = input;
			
			// Side branch - If the WiFi goes down while VA is in steady state,
			// don't call for QRS, fall back on the old WiFi behavior
			
			input.try_connect_wifi = true;
			expect ("009.001", base.va ().w ());
			
			input.running_wifi = true;
			expect ("009.002", base.va ().w ());
			
			input.try_connect_wifi = false;
			expect ("009.003", base.va ());
			
			input.running_wifi = false;
			expect ("009.004", base.va ());
			
			input = save_state;
		}
		
		// Server wants video call
		
		input.server_video_command = true;
		expect ("010", base.c ().va ());
		
		input.running_chromium = true;
		expect ("011", base.c ().va ());
		
		{
			const auto save_state = input;
			
			// Side branch - What if we have to fix WiFi in the middle of a call?
			
			input.try_connect_wifi = true;
			expect ("011.001", base.c ().va ().w ());
			
			input.running_wifi = true;
			expect ("011.002", base.c ().va ().w ());
			
			input.try_connect_wifi = false;
			expect ("011.003", base.c ().va ());
			
			input.running_wifi = false;
			expect ("011.004", base.c ().va ());
			
			input = save_state;
		}
		
		input.server_video_command = false;
		expect ("012", base.va ());
		
		input.running_chromium = false;
		expect ("013", base.va ());
		
		// Server wants VA off
		
		input.server_command = false;
		expect ("014", base);
		
		input.running_virtualert = false;
		expect ("015", base);
		
		{
			const auto save_state = input;
			
			// Side branch - If we lose WiFi, and VirtuAlert is not running,
			// but should be, we can theoretically call for a sensor reset and wifi
			// on the same tick. I'm not sure if this can actually happen, but
			// it's in my notes as a possible valid state.
			
			input = Input2 ();
			
			input.sensor_is_ready = false;
			// Must be here so that we'll call for 
			input.server_command = true;
			input.try_connect_wifi = true;
			expect ("015.001", base.sr ().w ());
			
			input.running_sensor_reset = true;
			input.running_wifi = true;
			expect ("015.002", base.w ());
			
			input.running_sensor_reset = false;
			input.sensor_is_ready = true;
			// I think this is impossible in practice. The server command cannot
			// change if there is no WiFi, unless the system reboots
			input.server_command = false;
			expect ("015.003", base.w ());
			
			input = save_state;
		}
		
		bool any_failed = false;
		
		for (const auto & step: recorded_steps) {
			if (to_fixed_code (step.actual) != to_fixed_code (step.expected)) {
				cerr << "Error: `test_4` failed case `" << step.id << "`" << endl;
				cerr << "Input:    " << to_fixed_code (step.input) << endl;
				cerr << "Expected: " << to_fixed_code (step.expected) << endl;
				cerr << "Actual:   " << to_fixed_code (step.actual) << endl;
				
				any_failed = true;
			}
		}
		
		if (any_failed) {
			return 1;
		}
		
		return 0;
	}
	// Test video calling on Persee
	int test_5 () {
		Input2 input;
		//Set the System Platform to Persee
		input.system_platform = Platform::Platform::Persee; 

		struct Step {
			string id;
			Input2 input;
			Output2 actual;
			Output2 expected;
		};
		
		vector <Step> recorded_steps;
		
		auto expect = [&] (string id, Output2Testable expected) {
			recorded_steps.push_back (Step {
				id,
				input,
				decide_3 (input),
				expected.inner,
			});
		};
		
		Output2Testable base;
		
		expect ("001", base);
		
		// QR cycle, as if we had no WiFi creds
		
		input.try_connect_wifi = true;
		expect ("002", base.qrs_start ());
		
		input.running_qr_scanner = true;
		expect ("003", base);
		
		{
			const auto save_state = input;
			
			// Side branch - If we get an Ethernet IP address while QRS is running,
			// cancel QRS.
			
			input.have_ethernet_ip = true;
			expect ("003.001", base.qrs_stop ());
			
			input.running_qr_scanner = false;
			expect ("003.002", base);
			
			input = save_state;
		}
		
		input.try_connect_wifi = false;
		input.wifi_configured = true;
		expect ("004", base);
		
		input.running_qr_scanner = false;
		expect ("005", base);
		
		{
			const auto save_state = input;
			
			// Side branch - Now that the WiFi has been configured, we'll never
			// run the QR scanner again, even if the camera is available
			
			input.try_connect_wifi = true;
			expect ("005.001", base.w ());
			
			input.running_wifi = true;
			expect ("005.002", base.w ());
			
			input.try_connect_wifi = false;
			expect ("005.003", base);
			
			input.running_wifi = false;
			expect ("005.004", base);
			
			input = save_state;
		}
		
		// Server wants VA on
		
		input.server_command = true;
		expect ("006", base.sr ());
		
		input.running_sensor_reset = true;
		expect ("007", base);
		
		input.sensor_is_ready = true;
		input.running_sensor_reset = false;
		expect ("008", base.va ());
		
		input.running_virtualert = true;
		expect ("009", base.va ());
		
		{
			const auto save_state = input;
			
			// Side branch - If the WiFi goes down while VA is in steady state,
			// don't call for QRS, fall back on the old WiFi behavior
			
			input.try_connect_wifi = true;
			expect ("009.001", base.va ().w ());
			
			input.running_wifi = true;
			expect ("009.002", base.va ().w ());
			
			input.try_connect_wifi = false;
			expect ("009.003", base.va ());
			
			input.running_wifi = false;
			expect ("009.004", base.va ());
			
			input = save_state;
		}
		
		// Server wants video call
		
		input.server_video_command = true;
		expect ("010", base.c ().va ());
		
		input.running_chromium = true;
		expect ("011", base.c ().va ());
		
		{
			const auto save_state = input;
			
			// Side branch - What if we have to fix WiFi in the middle of a call?
			
			input.try_connect_wifi = true;
			expect ("011.001", base.c ().va ().w ());
			
			input.running_wifi = true;
			expect ("011.002", base.c ().va ().w ());
			
			input.try_connect_wifi = false;
			expect ("011.003", base.c ().va ());
			
			input.running_wifi = false;
			expect ("011.004", base.c ().va ());
			
			input = save_state;
		}
		
		input.server_video_command = false;
		expect ("012", base.va ());
		
		input.running_chromium = false;
		expect ("013", base.va ());
		
		// Server wants VA off
		
		input.server_command = false;
		expect ("014", base);
		
		input.running_virtualert = false;
		expect ("015", base);
		
		{
			const auto save_state = input;
			
			// Side branch - If we lose WiFi, and VirtuAlert is not running,
			// but should be, we can theoretically call for a sensor reset and wifi
			// on the same tick. I'm not sure if this can actually happen, but
			// it's in my notes as a possible valid state.
			
			input = Input2 ();
			
			input.sensor_is_ready = false;
			// Must be here so that we'll call for 
			input.server_command = true;
			input.try_connect_wifi = true;
			expect ("015.001", base.sr ().w ());
			
			input.running_sensor_reset = true;
			input.running_wifi = true;
			expect ("015.002", base.w ());
			
			input.running_sensor_reset = false;
			input.sensor_is_ready = true;
			// I think this is impossible in practice. The server command cannot
			// change if there is no WiFi, unless the system reboots
			input.server_command = false;
			expect ("015.003", base.w ());
			
			input = save_state;
		}

		{

			input.system_platform = Platform::Platform::Persee;
			input.server_video_command = true;
			input.server_command = false;
			expect ("016", base.c ());
		
		}

		bool any_failed = false;
		
		for (const auto & step: recorded_steps) {
			if (to_fixed_code (step.actual) != to_fixed_code (step.expected)) {
				cerr << "Error: `test_5` failed case `" << step.id << "`" << endl;
				cerr << "Input:    " << to_fixed_code (step.input) << endl;
				cerr << "Expected: " << to_fixed_code (step.expected) << endl;
				cerr << "Actual:   " << to_fixed_code (step.actual) << endl;
				
				any_failed = true;
			}
		}
		
		if (any_failed) {
			return 1;
		}
		
		return 0;
	}
	int test () {
		if(0 != test_4 ())	{
			cerr << "Falied StateMachine::test_4"<< endl;
			return 1;
		}

		if(0 != test_5 ()) {
			cerr << "Falied StateMachine::test_5"<< endl;
			return 1;
		}

		return 0;
	}


}

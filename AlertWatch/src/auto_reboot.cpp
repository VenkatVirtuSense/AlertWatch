#include "auto_reboot.h"

#include <iostream>
#include <string>
#include <vector>
#include "singleton.h"
#include "database.h"

namespace AutoReboot {

using namespace std;

bool time_is_recent (int64_t now, int64_t time, int64_t thresh) {
	if (time == -1) {
		return false;
	}
	
	return time + thresh >= now;
}

Decision should_reboot_no_internet (
	const bool uptime_passed_thresh,
	const bool back_from_a_long_hang,
	const bool main_server_connected,
	const bool config_server_connected
) {
	if (! uptime_passed_thresh) {
		// We can never reboot in the first few minutes after launch
		return Decision::Uptime;
	}
	
	if (main_server_connected) {
		// We shouldn't reboot if we got a reply recently
		return Decision::MainServerConnected;
	}
	
	if (config_server_connected) {
		// We shouldn't reboot if we got a reply recently
		return Decision::ConfigServerConnected;
	}

	Singleton<RebootReasonMgr>::Instance().set_reboot_fix(ERebootReason::Network_Loss, false);
	
	if (back_from_a_long_hang) {
		// We shoudn't reboot, but power cycle the system if we are back from a long hang (one hour)
		return Decision::PowerCycle;
	}
	
	return Decision::Reboot;
}

int64_t get_reboot_thresh (
	bool main_ever_responded, 
	bool config_ever_responded,
	int64_t timeout_lost_network_s,
	int64_t timeout_never_had_network_s
) {
	if (main_ever_responded || config_ever_responded) {
		return timeout_lost_network_s;
	}
	else {
		return timeout_never_had_network_s;
	}
}

Decision should_reboot_no_internet (
    int64_t now,
    int64_t last_heartbeat_reply_time,
    int64_t last_config_reply_time,
    int32_t auto_reboot_timeout_s
) {
    // reboot thresh set to 1 hour
    const int64_t reboot_thresh = get_reboot_thresh (
        last_heartbeat_reply_time != -1,
        last_config_reply_time != -1,
        auto_reboot_timeout_s,
        3600
    ) * 1000;
    
    // set back_from_a_long_hang to true if equal to get_reboot_thresh
    const bool back_from_a_long_hang = reboot_thresh == 3600 * 1000;
    const bool uptime_passed_thresh = now >= reboot_thresh;
    const bool main_server_connected = time_is_recent (now, last_heartbeat_reply_time, reboot_thresh);
    const bool config_server_connected = time_is_recent (now, last_config_reply_time, reboot_thresh);
    
    return should_reboot_no_internet (
        uptime_passed_thresh,
        back_from_a_long_hang,
        main_server_connected,
        config_server_connected
    );
}


// This function is used to check if system has connection to servers (part of should_reboot_no_internet)
bool server_connected (
	int64_t now,
	int64_t last_heartbeat_reply_time,
	int64_t last_config_reply_time,
	int32_t auto_reboot_timeout_s
) {
	const int64_t reboot_thresh = get_reboot_thresh (
		last_heartbeat_reply_time != -1,
		last_config_reply_time != -1,
		auto_reboot_timeout_s,
		3600
	) * 1000;
	const bool main_server_connected = time_is_recent (now, last_heartbeat_reply_time, reboot_thresh);
	const bool config_server_connected = time_is_recent (now, last_config_reply_time, reboot_thresh);
	return main_server_connected && config_server_connected;
}

Decision should_reboot (
	int64_t now, 
	int64_t last_heartbeat_reply_time,
	int64_t last_config_reply_time,
	int32_t auto_reboot_timeout_s,
	bool updater_running
) {
	if (updater_running) {
		// We shouldn't reboot while an update is downloading
		return Decision::Updater;
	}

	return should_reboot_no_internet (now, last_heartbeat_reply_time, last_config_reply_time, auto_reboot_timeout_s);
}

namespace Tests {
	// Bravely trying to write Rust in C++ since 2019
	string bool_to_string (bool b) {
		if (b) {
			return "true";
		}
		else {
			return "false";
		}
	}

	struct TestCase {
		Decision expected;
		int64_t now;
		int64_t hb;
		int64_t config;
		bool updater_running;
	};
	
	int reboot_condition_test () {
		const int64_t minutes = 60 * 1000;
		
		vector <TestCase> test_cases {
			// If no server ever responded, power cycle after 1 hour
			{Decision::Uptime,  1 * minutes, -1, -1, false},
			{Decision::Uptime,  2 * minutes, -1, -1, false},
			{Decision::Uptime, 10 * minutes, -1, -1, false},
			{Decision::Uptime, 59 * minutes, -1, -1, false},
			{Decision::PowerCycle,  60 * minutes, -1, -1, false},
			{Decision::PowerCycle,  70 * minutes, -1, -1, false},
			// If any server ever responded, reboot after a shorter timeout
			
			// Can't reboot if either server replied recently
			{Decision::MainServerConnected, 6 * minutes, 5 * minutes, -1, false},
			{Decision::ConfigServerConnected, 6 * minutes, -1, 5 * minutes, false},
			
			{Decision::Reboot, 10 * minutes, 5 * minutes, -1, false},
			{Decision::Reboot, 10 * minutes, -1, 5 * minutes, false},
			{Decision::Reboot, 10 * minutes, 5 * minutes, 5 * minutes, false},
			
			{Decision::ConfigServerConnected, 12 * minutes, 5 * minutes, 11 * minutes, false},
			{Decision::MainServerConnected, 12 * minutes, 11 * minutes, 5 * minutes, false},

			// Can't reboot if an update is downloading
			{Decision::Updater,  1 * minutes, -1, -1, true},
			{Decision::Updater,  2 * minutes, -1, -1, true},
			{Decision::Updater, 10 * minutes, -1, -1, true},
			{Decision::Updater, 59 * minutes, -1, -1, true},
			{Decision::Updater,  60 * minutes, -1, -1, true},
			{Decision::Updater,  70 * minutes, -1, -1, true},
			{Decision::Updater, 6 * minutes, 5 * minutes, -1, true},
			{Decision::Updater, 6 * minutes, -1, 5 * minutes, true},
			{Decision::Updater, 10 * minutes, 5 * minutes, -1, true},
			{Decision::Updater, 10 * minutes, -1, 5 * minutes, true},
			{Decision::Updater, 10 * minutes, 5 * minutes, 5 * minutes, true},
			{Decision::Updater, 12 * minutes, 5 * minutes, 11 * minutes, true},
			{Decision::Updater, 12 * minutes, 11 * minutes, 5 * minutes, true},
		};
		
		for (size_t i = 0; i < test_cases.size (); i++) {
			const auto & test_case = test_cases [i];
			const auto expected = test_case.expected;
			const auto actual = should_reboot (
				test_case.now,
				test_case.hb,
				test_case.config,
				2 * 60,
				test_case.updater_running
			);
			
			if (actual != expected) {
				cerr << "reboot_condition_test failed at test case " << i << endl;
				cerr << "Expected " << static_cast<int>(expected) << endl;
				cerr << "Actual " << static_cast<int>(actual) << endl;
				return 1;
			}
		}
		
		return 0;
	}
}

}

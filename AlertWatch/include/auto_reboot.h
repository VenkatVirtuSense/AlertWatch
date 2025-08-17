#pragma once

#include <stdint.h>

#include "platform.h"

namespace AutoReboot {

enum class Decision {
	Reboot,
	PowerCycle,
	
	Timer,
	
	// "This platform doesn't reboot when its sensor is missing"
	Platform,
	AlertIsOn,
	CommandIsOff,
	SensorResetDidNotFail,
	Uptime,
	MainServerConnected,
	ConfigServerConnected,
	Updater,
};

// All timers are in `alertwatch_monotonic_time` space, which is milliseconds
// since AW started

Decision should_reboot_no_internet (
	int64_t now, 
	int64_t last_heartbeat_reply_time,
	int64_t last_config_reply_time,
	int32_t auto_reboot_timeout_s
);

bool server_connected (
	int64_t now, 
	int64_t last_heartbeat_reply_time,
	int64_t last_config_reply_time,
	int32_t auto_reboot_timeout_s
);

Decision should_reboot (
	int64_t now, 
	int64_t last_heartbeat_reply_time,
	int64_t last_config_reply_time,
	int32_t auto_reboot_timeout_s,
	bool updater_running
);

namespace Tests {
	int reboot_condition_test ();
}

}

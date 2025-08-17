#pragma once

#include <stdint.h>

// A class to handle long-running operations such as network polls and
// subprocesses, that must be timed out while running and started on
// intervals when working normally.

// The class has no side effects. You have to periodically call decide ()
// and react based on the enum it returns.

enum class ETimeoutActions {
	Pass,     // Do nothing, we're waiting on a timer.
	Start,    // Start the process, it's not running and its interval has passed.
	Restart,  // Stop and restart the process, it's running and its timeout has passed.
};

// There is no action for stopping alone, we assume 
// the subprocess will stop itself if it succeeds.

struct Timeout {
	Timeout (int64_t timeout, int64_t interval);
	
	ETimeoutActions decide (int64_t now, bool running);
	
private:
	int64_t last_start_time;
	int64_t timeout;
	int64_t interval;
};

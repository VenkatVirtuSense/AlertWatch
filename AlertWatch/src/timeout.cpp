#include "timeout.h"

Timeout::Timeout (int64_t timeout_arg, int64_t interval_arg):
	last_start_time (-1),
	timeout (timeout_arg),
	interval (interval_arg)
{
	//
}

ETimeoutActions Timeout::decide (int64_t now, bool running) {
	if (last_start_time > 0) {
		// If there's no previous poll time, we always start a poll.
		// If there is, we have to make more decisions:
		
		if (running) {
			if (now >= last_start_time + timeout) {
				// We've waited too long for a reply.
				// Abort and immediately re-start.
				last_start_time = now;
				return ETimeoutActions::Restart;
			}
			else {
				// Keep waiting.
				return ETimeoutActions::Pass;
			}
		}
		else {
			if (now >= last_start_time + interval) {
				// We've waited out our normal interval, start another poll.
				while (last_start_time < now) {
					last_start_time += interval;
				}
				last_start_time -= interval;
				return ETimeoutActions::Start;
			}
			else {
				// Keep waiting.
				return ETimeoutActions::Pass;
			}
		}
	}
	else {
		last_start_time = now;
		return ETimeoutActions::Start;
	}
	
	return ETimeoutActions::Pass;
}

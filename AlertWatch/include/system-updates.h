#pragma once

#include "logger.h"
#include "persistent-metrics.h"

struct WatchdogConfig;

namespace SystemUpdates {
	enum class Status {
		Installed,
		NotInstalled,
		
		// An error happened and we aren't sure if this update is installed or
		// not. The system might be in an inconsistent state.
		Error,
	};
	
	// May return Error if we're in an unknown state
	Status has_passwordless_sudo ();
	
	// Returns Installed or Error
	Status install (
		const Logger &, 
		const WatchdogConfig & cfg,
		const PersistentMetrics::StartReason,
		const std::string cpu_type
	);
}

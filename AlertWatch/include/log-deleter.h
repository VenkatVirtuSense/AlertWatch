#pragma once

#include <QString>

// Chalk mark log file deleter

namespace LogDeleter {

// These are not reloadable because the log deleter may run on the
// I/O worker thread

struct Config {
	QString sd_path;
	
	int32_t limit_high_mib = 190;
	int32_t limit_low_mib = 180;
	
	bool enable_debug = false;
	bool enable_delete = true;
};

void delete_old_logs (const Config & cfg);

}

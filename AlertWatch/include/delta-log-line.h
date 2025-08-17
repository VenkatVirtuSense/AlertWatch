#pragma once

#include <string>

struct DeltaLogLine {
	// e.g. "/media/ubuntu/VST_SD/alert_watch_logs/2020_10"
	std::string file_path;
	
	// e.g. "2020_10_07.txt"
	std::string file_name;
	
	// e.g. "aw_monotonic, 2700"
	// No newline
	std::string line;
};

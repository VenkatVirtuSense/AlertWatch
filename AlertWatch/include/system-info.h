#pragma once

#include <stdint.h>
#include <string>

struct SystemInfo {
	int64_t kernel_uptime_s;
	int64_t internal_disk_free_b;
	int64_t sd_card_free_b;
	std::string sd_card_id;
	
	// These are not parsed yet
	
	std::string alert_watch_vm_rss;
	std::string virtu_alert_vm_rss;
	
	// Does a bunch of syscalls into Linux
	
	SystemInfo (const std::string & sdcard_data_path, int64_t virtu_alert_pid);
	
	static int64_t get_kernel_uptime ();
};

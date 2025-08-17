#include "system-info.h"

#include <fstream>

#include <sys/statvfs.h>
#include <sys/sysinfo.h>

#include "platform.h"
#include "utils.h"

#include "Tracy.hpp"

using namespace std;

int64_t get_disk_free (const string & path) 
{
	struct statvfs s;
	statvfs (path.c_str (), &s);
	return (int64_t)s.f_bsize * (int64_t)s.f_bavail;
}

string get_vm_rss (const string & pid) {
	ifstream status;
	status.open ("/proc/" + pid + "/status", ifstream::binary);
	
	if (! status.is_open ()) {
		return "";
	}
	
	const string prefix ("VmRSS");
	string line;
	
	while (! status.eof ()) {
		std::getline (status, line);
		
		if (line.substr (0, prefix.size ()) == prefix) {
			return line;
		}
	}
	
	return "";
}

SystemInfo::SystemInfo (
	const string & sdcard_data_path,
	int64_t virtu_alert_pid
) {
	ZoneScoped;
	kernel_uptime_s = get_kernel_uptime ();
	
	// TODO: free memory, average CPU load, etc.
	
	internal_disk_free_b = get_disk_free ("/");
	sd_card_free_b = get_disk_free (sdcard_data_path);
	
	{
		const auto cid = string_from_file ("/sys/block/" + string (Platform::sdcard_block_name ()) + "/device/cid");
		
		// This file has a bunch of NULs at the end, I'm not sure why.
		const auto newline = cid.find ('\n');
		if (newline == string::npos) {
			sd_card_id = "";
		}
		else {
			sd_card_id = cid.substr (0, newline);
		}
	}
	
	// I think the RSS is in kilobytes?
	
	alert_watch_vm_rss = get_vm_rss ("self");
	
	if (virtu_alert_pid != 0) {
		virtu_alert_vm_rss = get_vm_rss (to_string (virtu_alert_pid));
	}
	else {
		virtu_alert_vm_rss = "0";
	}
}

int64_t SystemInfo::get_kernel_uptime () {
	struct sysinfo info;
	sysinfo (&info);
	return info.uptime;
}

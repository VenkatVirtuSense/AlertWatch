#pragma once

#include <string>

struct LastRun {
	bool existed;
	
	std::string version;
	std::string instance_id;
	std::string settings_update_status;
	bool updated_from_usb;
	
	LastRun ();
	
	// This should be const but the impl is simpler if it's not.
	void write ();
	void read ();
};

#pragma once

#include <string>
#include <vector>

#include <QString>

namespace Platform {
	using namespace std;
	
	enum class Platform {
		Nuc,
		Persee,
		PerseePlus,
	};
	
	// Constant at compile-time
	Platform get ();
	
	vector <string> netstat_paths (const string & eth_name, const string & wifi_name);
	
	const char * arch_name ();
	const char * chromium_name ();
	const char * curl_name ();
	vector <string> eth_names_2 ();
	const char * log_index_path ();
	const char * name ();
	const char * sdcard_block_name ();
	
	bool version_suffix_matches (const QString & version);
	
	// LD_LIBRARY_PATH environment variable used when starting VirtuAlert
	const char * vst_alert_ld_library_path ();
	vector <string> wifi_names_2 ();
	
	bool check_astra ();
	bool create_sdcard_symlink ();
	bool has_dropbear ();
	bool reboot_to_fix_camera ();
	bool reset_kinect_at_startup ();
}

#include "platform.h"

namespace Platform {
	Platform get () {
		return Platform::Persee;
	}
	
	vector <string> netstat_paths (const string & eth_name, const string & wifi_name) {
		const string eth (string ("/") + eth_name);
		const string wifi (string ("/") + wifi_name);
		
		const string eth_stat (eth + "/statistics");
		const string wifi_stat (wifi + "/statistics");
		
		return vector <string> {
			eth + "/carrier",
			
			eth_stat + "/collisions",
			eth_stat + "/rx_bytes",
			eth_stat + "/rx_crc_errors",
			eth_stat + "/rx_errors",
			eth_stat + "/rx_packets",
			eth_stat + "/tx_bytes",
			eth_stat + "/tx_carrier_errors",
			eth_stat + "/tx_errors",
			eth_stat + "/tx_packets",
			
			wifi + "/carrier",
			// Up and down count aren't available on the Persee's kernel
			
			wifi_stat + "/collisions",
			wifi_stat + "/rx_bytes",
			wifi_stat + "/rx_crc_errors",
			wifi_stat + "/rx_errors",
			wifi_stat + "/rx_packets",
			wifi_stat + "/tx_bytes",
			wifi_stat + "/tx_carrier_errors",
			wifi_stat + "/tx_errors",
			wifi_stat + "/tx_packets",
		};
	}
	
	const char * arch_name () {
		return "armv7";
	}
	
	const char * chromium_name () {
		return "chromium-browser";
	}
	
	const char * curl_name () {
		return "installed-version/AlertWatch/curl";
	}
	
	vector <string> eth_names_2 () {
		return vector <string> {
			"eth0",
		};
	}
	
	const char * log_index_path () {
		return "/media/ubuntu/VST_SD/log-index.json";
	}
	
	const char * name () {
		return "persee";
	}
	
	const char * sdcard_block_name () {
		return "mmcblk1";
	}
	
	bool version_suffix_matches (const QString & version) {
		return 
		version.endsWith ("-orbbec") ||
		version.endsWith ("-persee");
	}
	
	const char * vst_alert_ld_library_path () {
		return "installed-version/Alert:installed-version/Alert/alert_dependencies/opencv_3.4.7/lib:installed-version/Alert/alert_dependencies/opencv_3.1.0_withOpenMP/lib:installed-version/Alert/alert_dependencies/OpenNI-Linux-Arm-2.3/Redist/:installed-version/Alert/alert_dependencies";
	}
	
	vector <string> wifi_names_2 () {
		return vector <string> {
			"wlan0",
		};
	}
	
	bool check_astra             () { return  true; }
	bool create_sdcard_symlink   () { return  true; }
	bool has_dropbear            () { return false; }
	bool reboot_to_fix_camera    () { return  true; }
	bool reset_kinect_at_startup () { return false; }
}

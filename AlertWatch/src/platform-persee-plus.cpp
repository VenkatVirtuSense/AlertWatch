#include "platform.h"

namespace Platform {
	Platform get () {
		return Platform::PerseePlus;
	}
	
	vector <string> netstat_paths (const string & eth_name, const string & wifi_name) {
		const string eth (string ("/") + eth_name);
		const string wifi (string ("/") + wifi_name);
		
		const string eth_stat (eth + "/statistics");
		const string wifi_stat (wifi + "/statistics");
		
		return vector <string> {
			eth + "/carrier",
			eth + "/carrier_changes",
			
			eth_stat + "/collisions",
			eth_stat + "/rx_bytes",
			eth_stat + "/rx_crc_errors",
			eth_stat + "/rx_errors",
			eth_stat + "/rx_packets",
			eth_stat + "/tx_bytes",
			eth_stat + "/tx_carrier_errors",
			eth_stat + "/tx_errors",
			eth_stat + "/tx_packets",
			
			wifi + "/carrier_changes",
			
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
		return "aarch64";
	}
	
	const char * chromium_name () {
		return "chromium-browser";
	}
	
	const char * curl_name () {



		return "curl";
	}
	
	vector <string> eth_names_2 () {
		return vector <string> {
			"eth0",
		};
	}
	
	const char * log_index_path () {
		return "./VST_SD/log-index.json";
	}
	
	const char * name () {
		return "persee-plus";
	}
	
	const char * sdcard_block_name () {
		return "mmcblk1";
	}
	
	bool version_suffix_matches (const QString & version) {
		return 
		version.endsWith ("-persee-plus");
	}
	
	const char * vst_alert_ld_library_path () {
		return "installed-version/Alert:installed-version/Alert/alert_dependencies:/home/orbbec/VirtuSense/alert_dependencies/opencv-4.5.3/lib:/home/orbbec/VirtuSense/alert_dependencies/OrbbecSDK_1.1.6/lib";
	}
	
	vector <string> wifi_names_2 () {
		// The Persee Plus also has wlan1, which looks like just a second Wifi card?
		// I'm not sure how that works. We ignore it for now.
		
		return vector <string> {
			"wlan0",
		};
	}
	
	bool check_astra             () { return false; }
	bool create_sdcard_symlink   () { return false; }
	bool has_dropbear            () { return true;  }
	bool reboot_to_fix_camera    () { return false; }
	bool reset_kinect_at_startup () { return false; }
}

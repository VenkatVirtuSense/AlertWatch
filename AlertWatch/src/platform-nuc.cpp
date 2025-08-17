#include "platform.h"

namespace Platform {
	Platform get () {
		return Platform::Nuc;
	}
	
	vector <string> netstat_paths (const string & eth_name, const string & wifi_name) {
		const string eth (string ("/") + eth_name);
		const string wifi (string ("/") + wifi_name);
		
		const string eth_stat (eth + "/statistics");
		const string wifi_stat (wifi + "/statistics");
		
		return vector <string> {
			eth + "/carrier",
			eth + "/carrier_changes",
			eth + "/carrier_down_count",
			eth + "/carrier_up_count",
			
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
			wifi + "/carrier_down_count",
			wifi + "/carrier_up_count",
			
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
		return "x64";
	}
	
	const char * chromium_name () {
		return "chromium";
	}
	
	const char * curl_name () {
		return "curl";
	}
	
	vector <string> eth_names_2 () {
		return vector <string> {
			"eno1",
			"enp1s0",
			"enp4s0",
			// Seen on 10052018 (48:21:0b:34:b6:2e)
			"enp86s0",
			"enp87s0",
			"enp88s0",
		};
	}
	
	const char * log_index_path () {
		return "./VST_SD/log-index.json";
	}
	
	const char * name () {
		return "nuc";
	}
	
	const char * sdcard_block_name () {
		return "mmcblk0";
	}
	
	bool version_suffix_matches (const QString & version) {
		return 
		version.endsWith ("-nuc") ||
		version.endsWith ("-x86_64");
	}
	
	const char * vst_alert_ld_library_path () {
          return "installed-version/Alert:installed-version/Alert/"
                 "alert_dependencies:/opt/intel/openvino_2021/opencv/lib:/opt/"
                 "intel/openvino_2021/inference_engine/lib/intel64:/opt/intel/"
                 "openvino_2021/deployment_tools/ngraph/lib:installed-version/"
                 "Alert/alert_dependencies:installed-version/Alert/";
        }
	
	vector <string> wifi_names_2 () {
		return vector <string> {
			"wlo1",
			"wlp0s20f3",
			"wlp2s0",
		};
	}
	
	bool check_astra             () { return false; }
	bool create_sdcard_symlink   () { return false; }
	bool has_dropbear            () { return  true; }
	bool reboot_to_fix_camera    () { return  true; }
	bool reset_kinect_at_startup () { return  true; }
}

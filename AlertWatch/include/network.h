#pragma once

#include <string>

#include <QHostAddress>
#include <QString>

namespace Network {
	using namespace std;
	
	struct InterfaceInfo {
		QHostAddress first_ip;
		QString ips;
		QString mac;
		bool has_link_local = false;
	};
	
	struct AllInterfacesInfo {
		string eth_name;
		string wifi_name;
		
		AllInterfacesInfo ();
		
		InterfaceInfo get_wifi_info ();
		InterfaceInfo get_eth_info ();
		
		string get_netstat_json_string ();
	};
	
	bool isLinkLocal (QHostAddress addr);
	
	int test ();
}

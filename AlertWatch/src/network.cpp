#include "network.h"

#include <iostream>
#include <vector>

#include <QNetworkInterface>
#include <QStringList>

#include "json.hpp"
#include "Tracy.hpp"

#include "platform.h"
#include "utils.h"

namespace Network {

using namespace std;
using json = nlohmann::json;

// The Persee's version of Qt doesn't have `QHostAddress::isLinkLocal`

bool isLinkLocal (QHostAddress addr) {
	// Copied from Qt's source code
	
	if ((addr.toIPv4Address () & 0xffff0000U) == 0xa9fe0000U) {
		return true;
	}
	
	{
		const auto ipv6 = addr.toIPv6Address ();
		
		if (ipv6 [0] == 0xfe && ipv6 [1] == 0x80) {
			return true;
		}
	}
	
	return false;
}

InterfaceInfo get_net_interface_info_q (QString name) {
	const auto interface = QNetworkInterface::interfaceFromName (name);
	
	const auto mac = interface.hardwareAddress ();
	const auto ip_list = interface.addressEntries ();
	
	QStringList ip_strings;
	bool has_link_local = false;
	
	for (const auto & ip: ip_list) {
		has_link_local |= isLinkLocal (ip.ip ());
		ip_strings.push_back (ip.ip ().toString ());
	}
	
	QHostAddress first_ip;
	if (! ip_list.isEmpty ()) {
		first_ip = ip_list.first ().ip ();
	}
	
	return InterfaceInfo {
		first_ip,
		ip_strings.join (" "),
		mac,
		has_link_local,
	};
}

InterfaceInfo get_net_interface_info (const string & name) {
	return get_net_interface_info_q (QString::fromUtf8 (QByteArray::fromStdString (name)));
}

json get_netstat_json (const vector <string> & paths) {
	const string net ("/sys/class/net");
	
	json j;
	for (const auto & path: paths) {
		auto val = string_from_file (net + path);
		if (val.size () > 1) {
			// All these have a trailing newline which I don't need
			val.resize (val.size () - 1);
		}
		j [path] = val;
	}
	
	return j;
}

string AllInterfacesInfo::get_netstat_json_string () {
	ZoneScoped;
	const auto paths = Platform::netstat_paths (eth_name, wifi_name);
	const auto j = get_netstat_json (paths);
	return j.dump ();
}

AllInterfacesInfo::AllInterfacesInfo () {
	for (const auto & name: Platform::eth_names_2 ()) {
		const auto eth = get_net_interface_info (name);
		if (! eth.mac.isEmpty ()) {
			eth_name = name;
			break;
		}
	}
	
	for (const auto & name: Platform::wifi_names_2 ()) {
		const auto wifi = get_net_interface_info (name);
		if (! wifi.mac.isEmpty ()) {
			wifi_name = name;
			break;
		}
	}
}

InterfaceInfo AllInterfacesInfo::get_wifi_info () {
	return get_net_interface_info (wifi_name);
}

InterfaceInfo AllInterfacesInfo::get_eth_info () {
	return get_net_interface_info (eth_name);
}

int test () {
	AllInterfacesInfo info;
	
	const auto eth_mac = info.get_eth_info ().mac.toUtf8 ().toStdString ();
	const auto wifi_mac = info.get_wifi_info ().mac.toUtf8 ().toStdString ();
	
	cerr << "Eth MAC  = `" << eth_mac << "`" << endl;
	cerr << "WiFi MAC = `" << wifi_mac << "`" << endl;
	
	cerr << info.get_netstat_json_string () << endl;
	
	if (eth_mac.empty ()) {
		return 1;
	}
	
	if (wifi_mac.empty ()) {
		return 1;
	}
	
	return 0;
}

}

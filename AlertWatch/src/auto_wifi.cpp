#include "auto_wifi.h"

#include <QDebug>
#include <QProcess>

#include "network.h"
#include "platform.h"

namespace AutoWifi {

using namespace std;

bool check_need_to_connect () {
	QProcess p;
	p.start ("nmcli", QStringList {
		"d",
		"status",
	});
	
	p.waitForFinished ();
	
	while (true) {
		const auto line = p.readLine ();
		if (line.isEmpty ()) {
			break;
		}
		
		if (line.contains ("wifi")) {
			if (line.contains (" connected")) {
				return false;
			}
		}
	}
	
	return true;
}

int run_auto_wifi (QStringList args) {
	if (args.size () < 5) {
		qDebug() << "Usage: ./AlertWatch connect-to-wifi <ssid> <password> <enable_auto_wifi_rescan>";
		return 0;
	}

	const auto ssid = args [2];
	const auto password = args [3];
	const auto enable_auto_wifi_rescan = (args[4] == "true") ? true : false;
	
	if (! check_need_to_connect ()) {
		qDebug () << "Wifi already connected";
		return 0;
	}

	// Perform a rescan before establish a new connection for possible better access point
	if (enable_auto_wifi_rescan) {		
		// Explicitly search ssid as it may be a hidden network
		QProcess::execute ("nmcli", QStringList {
			"device",
			"wifi",
			"rescan",
			"ssid",
			ssid,
		});
	}
	
	const QString name ("AlertWatch Wifi aem66px");
	const Network::AllInterfacesInfo network_ifaces;
	const auto ifname = QString::fromUtf8 (QByteArray::fromStdString (network_ifaces.wifi_name));
	
	// Don't care if this fails
	
	QProcess::execute ("nmcli", QStringList {
		"c",
		"delete",
		name,
	});
	
	// Thank you to Pocokman on Stack Overflow
	QProcess::execute ("nmcli", QStringList {
		"c",
		"add",
		"type",
		"wifi",
		"con-name",
		name,
		"ifname",
		ifname,
		"ssid",
		ssid,
	});
	
	if (! password.isEmpty ()) {
		QProcess::execute ("nmcli", QStringList {
			"c",
			"modify",
			name,
			"wifi-sec.key-mgmt",
			"wpa-psk",
			"wifi-sec.psk",
			password,
		});
	}

	QProcess::execute ("nmcli", QStringList {
		"c",
		"up",
		name,
	});
	
	// For compatibility with the Lua script, return 1 if we tried to connect.
	// The caller will check again or call us again, and we'll return 0
	// if check_need_to_connect is false.
	
	return 1;
}

}

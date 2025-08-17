#include <string>

#include <QString>

namespace AlertTester {

using namespace std;

QString virtu_alert_repo () {
	return "/home/user/VirtuSense/VirtuAlertOrbbec";
}

QString alert_watch_repo () {
	return "/home/user/VirtuSense/AlertWatch";
}

QString platform_name () {
	return "nuc";
}

string default_tester_root () {
	return "/home/user/VirtuSense/tester-daemon";
}

}

#pragma once

#include <stdint.h>
#include <string>
#include <optional>

#include <QNetworkConfigurationManager>
#include <QObject>
#include <QProcess>

#include "io-thread.h"
#include "logger.h"
#include "wifi-config.h"

namespace Wifi {

using namespace std;

struct Config;
struct TickArgs;

struct DecisionOutput {
	bool stop_script_timed_out = false;
	bool stop_script_success = false;
	optional <NetworkConfig> start_script = nullopt;
	size_t nextWifiNetworkToTry = 0;
	
	bool operator == (const DecisionOutput &) const;
	bool operator != (const DecisionOutput &) const;
};

class Manager : public QObject {
	Q_OBJECT
public:
	DecisionOutput tick (const TickArgs & args, const WifiLayers & newWifiConfig);
	
	int32_t get_connect_count () const;
	
	Manager (IoThread & input_io_thread, const DayLogger & wifi_logger);
	// ~Manager () {};
	
	Manager (const Manager &) = delete;
	Manager (Manager &&) = delete;
	
	Manager & operator = (const Manager &) = delete;
	Manager & operator = (Manager &&) = delete;

	void log_nmcli_output();
protected slots:
	void wifi_process_finished(int, QProcess::ExitStatus);
	void networkOnlineStateChanged(bool is_online);
protected:
	IoThread & io_thread;
	const DayLogger & logger;
private:
	QProcess wifi_process;
	QNetworkConfigurationManager m_network_manager;
	size_t nextWifiNetworkToTry;
	int64_t wifi_launch_time;
	WifiLayers last_network_config;
	int32_t connect_count;
	string last_ssid;

	optional<QString> get_nmcli_wifi_list();
	optional<QString> get_nmcli_active_wifi();
};

int test ();

}

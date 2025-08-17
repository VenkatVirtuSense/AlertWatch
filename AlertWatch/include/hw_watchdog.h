#pragma once
#include <cstdint>
#include <string>
#include <deque>
#include <QProcess>
#include <QObject>

#include "io-thread.h"
#include "logger.h"
#include "timeout-curl.h"

namespace HW_Watchdog
{
	using namespace std;

	const int test();

	enum class CommandType {
		PET,
		DISARM,
		UPTIME,
		CHIP_VERSION,
		MODEL_VERSION,
		FIRMWARE_VERSION
	};

	enum class CommandProcessExitStatus {
		NotStarted,
		Error,
		Normal
	};

    struct Config{
        bool enable_watchdog = true;
        int64_t watchdog_kernel_uptime_threshold_s = 300; // unit: seconds
		int64_t hw_watchdog_pet_interval = 20000; // unit: milliseconds (default as 20s, will be load from watchdog-config)
		int64_t hw_watchdog_check_uptime_interval = 30000; // unit: milliseconds (default as 30s, will be load from watchdog-config)
        QString vst_alert_ld_library_path;
		CommandType command = CommandType::PET;
		QString vst_alert_exe = "installed-version/Alert/VirtuAlertOrbbec";
    };

    struct TickArgs{
        int64_t now = 0;
        int64_t kernel_uptime_s = 0;
        Config config;
    };

    struct DecisionOutput {
        bool start_va = false;
        bool stop_va_timed_out = false;
        bool kill_and_restart = false;

		string to_fixed_code () const {
			string s ("000");
			size_t i = 0;
			s[i++] = start_va ? '1' : '0';
			s[i++] = stop_va_timed_out ? '1' : '0';
			s[i++] = kill_and_restart ? '1' : '0';
			return s;
		}
    };

	struct DecisionInput {
        bool va_watchdog_running = false;
        int64_t script_start_time = 0;
        TickArgs tick_args;
		CommandType next_command;
    };

	struct TestCase {
		DecisionOutput expected;
		DecisionInput test_input;
		CommandProcessExitStatus process_exit_status;
	};

	const std::unordered_map<CommandType, string> command_map = {
		{CommandType::PET, "--pet-watchdog"},
		{CommandType::DISARM, "--disarm-watchdog"},
		{CommandType::UPTIME, "--get-watchdog-uptime"},
		{CommandType::CHIP_VERSION, "--get-watchdog-chip-version"},
		{CommandType::MODEL_VERSION, "--get-watchdog-model-number"}, 
		{CommandType::FIRMWARE_VERSION, "--get-watchdog-firmware-version"}
	};

    class WatchdogManager : public QObject {
		Q_OBJECT
	public:
		explicit WatchdogManager (IoThread & input_io_thread, const DayLogger & hw_watchdog_logger);

        void tick(const TickArgs args);
		CommandProcessExitStatus get_hw_watchdog_status() const;
		int decide_test();
		string hw_watchdog_serial_port_status_to_string(const HW_Watchdog::CommandProcessExitStatus hw_watchdog_serial_port_status) const;
		string get_chip_version();
		string get_firmware_version();
		string get_model_number();
		string get_uptime();
		string command_to_string(CommandType command) const {
			return command_map.find(command) != command_map.end() ? command_map.at(command) : "";
		};
	protected:
		IoThread & io_thread;
		const DayLogger & logger;
	protected slots:
		void command_process_finished (int exit_code, QProcess::ExitStatus exit_status);
	private:
		QProcess process;
		deque<CommandType> command_queue;
        int64_t script_start_time = 0;
		int64_t next_pet_ms = 0;
		int64_t next_check_uptime_ms = 0;
		CommandProcessExitStatus process_exit_status = CommandProcessExitStatus::NotStarted;
		CommandProcessExitStatus prev_process_exit_status = CommandProcessExitStatus::NotStarted;

		string chip_version;
		string firmware_version;
		string model_number;
		string uptime;

        DecisionOutput decide(const DecisionInput input) const;
		void addCommandToQueue(const CommandType command);
    };
} 

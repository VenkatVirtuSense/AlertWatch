#include <iostream>
#include <vector>
#include <QDebug>
#include <unordered_map>
#include "hw_watchdog.h"

namespace HW_Watchdog
{
	WatchdogManager::WatchdogManager (
		IoThread & input_io_thread, 
		const DayLogger & hw_watchdog_logger
	) : QObject (nullptr), 
		io_thread (input_io_thread),
		logger(hw_watchdog_logger) {
		connect (&process, SIGNAL (finished (int, QProcess::ExitStatus)), this, SLOT (command_process_finished (int, QProcess::ExitStatus)));
		// request version info once per instance
		addCommandToQueue(CommandType::CHIP_VERSION);
		addCommandToQueue(CommandType::MODEL_VERSION);
		addCommandToQueue(CommandType::FIRMWARE_VERSION);
	}

	void WatchdogManager::command_process_finished (int exit_code, QProcess::ExitStatus exit_status) {
		process_exit_status = (exit_code == 0 && exit_status == QProcess::NormalExit) ? CommandProcessExitStatus::Normal : CommandProcessExitStatus::Error;
		prev_process_exit_status = process_exit_status;

		if (command_queue.empty()) {
			return;
		}
		const auto finished_command = command_queue.front();
		command_queue.pop_front();

		logger.line(io_thread, "DO6ZHWC6 VA hw_watchdog subcommand finished with: " + to_string(exit_code) + " " + command_to_string(finished_command));

		auto response = process.readAllStandardOutput().split('\n').last().toStdString();
		if (response.size() >= 2 && response.substr(response.size() - 2) == "OK") { // remove the last "OK" in response info string
			response.erase(response.size() - 2);
		}

		if (!response.empty()) {
			if (finished_command == CommandType::UPTIME) {
				uptime = response;
			} else if (finished_command == CommandType::CHIP_VERSION) {
				chip_version = response;
			} else if (finished_command == CommandType::MODEL_VERSION) {
				model_number = response;
			} else if (finished_command == CommandType::FIRMWARE_VERSION) {
				firmware_version = response;
			}
		}
	}

	CommandProcessExitStatus WatchdogManager::get_hw_watchdog_status() const {
		return prev_process_exit_status;
	}

	void WatchdogManager::addCommandToQueue(const CommandType command) {
		if (command == CommandType::PET) {
			command_queue.push_front(command);
			return;
		} 
		if (command == CommandType::DISARM) {
			command_queue.clear();
		}
		command_queue.push_back(command);
	}

	void WatchdogManager::tick(const TickArgs args)
	{
        if(!args.config.enable_watchdog){ 
            return;
        }

		// 1. Try to add the input command to the queue
		// If the command (pet or uptime) has not exceeded the interval threshhold, will not enque it, but always enque disarm command
		// Always "prioritize" pet command

		if (args.config.command == CommandType::PET) {
			// Don't pet the watchdog with in 5 minutes of Linux kernel uptime
			if(args.kernel_uptime_s > args.config.watchdog_kernel_uptime_threshold_s){
				if (next_pet_ms < args.now) {
					addCommandToQueue(CommandType::PET);
					next_pet_ms = args.now + args.config.hw_watchdog_pet_interval;
				}
			}
		} else if (args.config.command == CommandType::UPTIME) {
			// Don't request the watchdog uptime with in 5 minutes of Linux kernel uptime
			if(args.kernel_uptime_s > args.config.watchdog_kernel_uptime_threshold_s){
				if (next_check_uptime_ms < args.now) {
					addCommandToQueue(CommandType::UPTIME);
					next_check_uptime_ms = args.now + args.config.hw_watchdog_check_uptime_interval;
				}
			}
		} else if (args.config.command == CommandType::DISARM) {
			addCommandToQueue(CommandType::DISARM);
		}

		if(command_queue.empty()){
			return;
		}

		// 2. Get the next command from the queue and make the decision
		// No deque happens here, the command will get popped when it finished

		const auto next_command = command_queue.front();
		const auto command_arg = command_to_string(next_command);
		if (command_arg.empty()) {
			return;
		}

		// - Disarm command has the highest priority
		// - Only process the next command when the previous one finished
		// - Timeout the previous command if it takes too long to finish
        const DecisionOutput decision = decide(DecisionInput{
            process.state() != QProcess::NotRunning,
            script_start_time,
            args,
            next_command
        });
        if(decision.kill_and_restart){
			logger.line(io_thread, "E2D7EWFV Starting VA with disarm subcommand " + command_arg);

            process.terminate();
			logger.line(io_thread, "Terminating current VA hw_watchdog subcommand");
            if(!process.waitForFinished(5000)){
				logger.line(io_thread, "Terminating current VA hw_watchdog subcommand timed out, killing it");
                process.kill();
            }
            
            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert("LD_LIBRARY_PATH", args.config.vst_alert_ld_library_path);
            process.setProcessEnvironment(env);
            process.start(args.config.vst_alert_exe, QStringList{QString::fromStdString(command_arg)});
            process.setProcessChannelMode(QProcess::ForwardedChannels);

            if(!process.waitForFinished(5000)){
				logger.line(io_thread, "Starting VA with disarm subcommand timed out, killing it");
                process.kill();
                return;
            }

            script_start_time = args.now;
        }else if(decision.start_va){
			logger.line(io_thread, "T4UOWXA4 Starting VA with subcommand " + command_arg);

            QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
            env.insert("LD_LIBRARY_PATH", args.config.vst_alert_ld_library_path);
            process.setProcessEnvironment(env);
			process.setProcessChannelMode(QProcess::MergedChannels);
            process.start(args.config.vst_alert_exe, QStringList{QString::fromStdString(command_arg)});
            process.setProcessChannelMode(QProcess::ForwardedChannels);

            script_start_time = args.now;
        }else if(decision.stop_va_timed_out){
			logger.line(io_thread, "3BJPBB3Z Stopping VA with subcommand - timed out " + command_arg);
            process.kill();
        }
	}

	DecisionOutput WatchdogManager::decide(const DecisionInput input) const
	{
        DecisionOutput output;
        if(input.next_command == CommandType::DISARM){
            output.kill_and_restart = true;
            return output;
        }
		if (!input.va_watchdog_running) {
			output.start_va = true;
		} else if (input.va_watchdog_running && input.tick_args.now - input.script_start_time > 5000) {
			output.stop_va_timed_out = true;
		}
        return output;
    }

	string WatchdogManager::hw_watchdog_serial_port_status_to_string(const HW_Watchdog::CommandProcessExitStatus hw_watchdog_serial_port_status) const {
		switch (hw_watchdog_serial_port_status) {
			case HW_Watchdog::CommandProcessExitStatus::Normal:
				return "Success";
				break;
			case HW_Watchdog::CommandProcessExitStatus::Error:
				return "Error - Failed to open serial port";
				break;
			case HW_Watchdog::CommandProcessExitStatus::NotStarted:
				return "Error - Empty response from hw-watchdog";
				break;
			default:
				return "Unknown"; // should not reach to this status
				break;
		}
	}

	string WatchdogManager::get_chip_version() {
		return chip_version;
	}

	string WatchdogManager::get_firmware_version() {
		return firmware_version;
	}

	string WatchdogManager::get_model_number() {
		return model_number;
	}

	string WatchdogManager::get_uptime() {
		return uptime;
	}

	int WatchdogManager::decide_test() {
		vector <TestCase> test_cases {
			// Input: va_watchdog_running, script_start_time, {now, kernel_uptime_s}, next_command
			// Output: start_va, stop_va_timed_out, kill_and_restart
			
			// (1.) va_watchdog_running is false, we should try to run it
			{DecisionOutput{true, false, false}, DecisionInput{false, 0, TickArgs{0, 0}, CommandType::PET}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{true, false, false}, DecisionInput{false, 0, TickArgs{2000, 299}, CommandType::PET}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{true, false, false}, DecisionInput{false, 0, TickArgs{2000, 300}, CommandType::PET}, CommandProcessExitStatus::NotStarted},
			// (2.) timeout
			{DecisionOutput{false, true, false}, DecisionInput{true, 0, TickArgs{60000, 301}, CommandType::PET}, CommandProcessExitStatus::NotStarted}, 
			{DecisionOutput{false, true, false}, DecisionInput{true, 10000, TickArgs{60030, 303}, CommandType::PET}, CommandProcessExitStatus::Normal}, 
			{DecisionOutput{false, true, false}, DecisionInput{true, 10000, TickArgs{60060, 305}, CommandType::PET}, CommandProcessExitStatus::NotStarted}, 
			// (3.) disarm hw-watchdog (should disarm at any given time)
			{DecisionOutput{false, false, true}, DecisionInput{false, 0, TickArgs{0, 0}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{false, 0, TickArgs{2000, 299}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{false, 0, TickArgs{2000, 300}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{false, 0, TickArgs{10000, 301}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{false, 10000, TickArgs{12000, 303}, CommandType::DISARM}, CommandProcessExitStatus::Normal},
			{DecisionOutput{false, false, true}, DecisionInput{false, 10000, TickArgs{14000, 305}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{false, 10000, TickArgs{20000, 311}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
			{DecisionOutput{false, false, true}, DecisionInput{true, 20000, TickArgs{22000, 313}, CommandType::DISARM}, CommandProcessExitStatus::Error},
			{DecisionOutput{false, false, true}, DecisionInput{false, 20000, TickArgs{24000, 315}, CommandType::DISARM}, CommandProcessExitStatus::NotStarted},
		};
		
		for (size_t i = 0; i < test_cases.size (); i++) {
			const auto & test_case = test_cases [i];
			const auto expected = test_case.expected;
			process_exit_status = test_case.process_exit_status;
			const auto actual = decide (test_case.test_input);
			
			if (actual.to_fixed_code () != expected.to_fixed_code ()) {
				cerr << "hw_watchdog decide function test failed at test case " << i << endl;
				cerr << "Expected " << expected.to_fixed_code () << endl;
				cerr << "Actual " << actual.to_fixed_code () << endl;
				return 1;
			}
		}
		
        return 0;
    }

	const int test() {
		IoThreadConfig io_config; 
		io_config.start_thread = false; // do not start the io_thread for testing
		IoThread io_thread(io_config);
		DayLogger hw_logger("./VST_SD/alert_watch_logs", "_hw_watchdog.txt");

		WatchdogManager test_manager(io_thread, hw_logger);
		const auto rc = test_manager.decide_test();
		return rc;
	}
}

#pragma once

#include <memory>
#include <optional>
#include <stdint.h>
#include <string>

#include "delta-log-line.h"
#include "io-thread-metrics.h"
#include "system-info.h"
#include "wifi-config.h"

struct IoThreadConfig {
	int32_t simulated_io_slowdown_ms = 0;
	uint32_t max_queue_size = 100;
	std::string sdcard_data_path = "./VST_SD";
	std::string sdcard_config_path = "./VST_SD";
	bool start_thread = true;
};

namespace LogDeleter {
	struct Config;
}

struct IoThread {
	IoThread (IoThreadConfig cfg);
	~IoThread ();
	
	IoThread (const IoThread &) = delete;
	IoThread (const IoThread &&) = delete;
	IoThread & operator = (const IoThread &) = delete;
	IoThread & operator = (const IoThread &&) = delete;
	
	// All the threading stuff is contained in the pimpl,
	// so it's safe to call these from the main thread without locking.
	// IoThread will lock internally, similar to DebugDataRecorder in VirtuAlert.
	
	// Queues a write to the delta log. Returns true if the queue succeeded.
	// If the I/O thread is disabled, writes the line synchronously 
	// and returns true if all I/O calls returned without error.
	
	bool enqueue_delta_line (DeltaLogLine && l);
	
	// Requests a log deletion pass. Runs immediately if the worker thread is disabled.
	// These don't queue - If one is requested and you request a second one,
	// it's possible for only one to run.
	
	void enqueue_delete_old_logs (const LogDeleter::Config &);
	
	// We have to know this so we can use SystemInfo
	
	void set_virtualert_pid (int64_t process_id);
	
	// Tries to stop the worker thread gracefully.
	// Returns true if the thread joined and is not hung.
	// If it returns false, the thread is not responding and the caller should
	// destroy the process with std::terminate (i.e. throw an exception)
	
	bool join (uint32_t timeout_ms);
	
	// Retrieve stats. This locks, so there's no point retrieving them one-by-one.
	
	IoThreadMetrics metrics ();
	std::optional <SystemInfo> get_system_info ();
	Wifi::WifiLayers get_wifi_config ();
	
private:
	struct Impl;
	std::unique_ptr <Impl> p_impl;
};

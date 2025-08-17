#include "io-thread.h"

#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <optional>
#include <queue>

#include <QDir>
#include <QFile>

#include "rustex.h"
#include "Tracy.hpp"
#include "client/TracyLock.hpp"

#include "log-deleter.h"
#include "system-info.h"
#include "utils.h"

using namespace std;
using namespace std::chrono;

void simulate_io_slowdown (const IoThreadConfig & cfg) {
	if (cfg.simulated_io_slowdown_ms > 0) {
		std::this_thread::sleep_for (std::chrono::milliseconds (cfg.simulated_io_slowdown_ms));
	}
}

struct IoThread::Impl {
	// This is almost the same as Tracy's ZoneScoped but I don't want a hard
	// dependency on Tracy for business logic.

	struct TimerScoped {
		IoThread::Impl & parent;
		time_point <steady_clock> start_time;
		
		TimerScoped (IoThread::Impl & p): 
			parent (p),
			start_time (steady_clock::now ())
		{
			simulate_io_slowdown (p.cfg);
		}
		
		~TimerScoped () {
			const auto end_time = steady_clock::now ();
			const auto dur = duration_cast <microseconds> (end_time - start_time);
			
			parent.count_op_time (dur.count ());
		}
		
		TimerScoped (const TimerScoped &) = delete;
		TimerScoped (TimerScoped &&) = delete;
		
		TimerScoped & operator = (const TimerScoped &) = delete;
		TimerScoped & operator = (TimerScoped &&) = delete;
	};
	
	struct ConsumedInputs {
		// All delta log lines to write.
		
		queue <DeltaLogLine> delta_log_queue;
		
		// Configuration for deleting old logs. If null, don't delete old logs.
		
		optional <LogDeleter::Config> log_cfg;
	};
	
	struct SharedState {
		// Consumed inputs
		
		ConsumedInputs consumed_inputs;
		
		// Reusable inputs
		
		int64_t virtualert_pid;
		bool join_requested;
		
		// If not true, the thread _may_ be running but exiting. It is safe to
		// join in that state.
		bool is_running;
		
		// Outputs
		
		IoThreadMetrics metrics;
		
		optional <SystemInfo> system_info;
		Wifi::WifiLayers wifi_config;
		
		SharedState ():
			virtualert_pid (0),
			join_requested (false),
			is_running (true)
		{
			for (const auto thresh: {
				30,
				100,
				300,
				1000,
				3000,
				10 * 1000,
				30 * 1000,
				100 * 1000,
				300 * 1000,
				1000 * 1000,
			}) {
				metrics.ops_histo.add_bucket (thresh);
			}
		}
	};
	
	// Locks the mutexes in the correct order and then allows deref
	// to the shared state. Notifies the condvar when it leaves scope.
	
	struct EnqueueScope {
		IoThread::Impl & parent;
		unique_lock <mutex> condvar_lock;
		rustex::mutex<IoThread::Impl::SharedState>::mut_guard l;
		
		EnqueueScope (IoThread::Impl & p):
			parent (p),
			condvar_lock (p.condvar_mutex),
			l (p.m_mutex.lock_mut ())
		{
			
		}
		
		~EnqueueScope () {
			parent.condvar.notify_one ();
		}
		
		IoThread::Impl::SharedState * operator->() const noexcept { return &*l; }
		IoThread::Impl::SharedState & operator*() const noexcept { return *l; }
		
		EnqueueScope (const EnqueueScope &) = delete;
		EnqueueScope (EnqueueScope &&) = delete;
		
		EnqueueScope & operator = (const EnqueueScope &) = delete;
		EnqueueScope & operator = (EnqueueScope &&) = delete;
	};
	
	IoThreadConfig cfg;
	std::thread thread;
	condition_variable condvar;
	mutex condvar_mutex;
	rustex::mutex <SharedState> m_mutex;
	
	// Functions
	
	Impl (IoThreadConfig cfg);
	~Impl () {
		cerr << "Destroying IoThread::impl" << endl;
	}
	
	void task ();
	
	// This stuff is also exported by IoThread itself
	
	// Falls back on write_delta_line if I/O thread is disabled
	bool enqueue_delta_line (DeltaLogLine && line);
	void enqueue_delete_old_logs (const LogDeleter::Config &);
	
	void set_virtualert_pid (int64_t pid) {
		auto l = m_mutex.lock_mut ();
		l->virtualert_pid = pid;
	}
	
	void count_op_time (int64_t us) {
		auto l = m_mutex.lock_mut ();
		auto & m = l->metrics;
		
		if (m.us_per_op_smoothed == -1) {
			m.us_per_op_smoothed = us;
		}
		
		int64_t exp_den = 10;
		int64_t exp_num = 2;
		
		// Exponential smoothing
		m.us_per_op_smoothed = ((m.us_per_op_smoothed * (exp_den - exp_num)) + (us * exp_num)) / exp_den;
		
		m.ops_histo.add_sample (us);
		
		TracyPlot ("us_per_op_smoothed", m.us_per_op_smoothed);
	}
	
	bool already_tried_to_join = false;
	
	bool join (uint32_t timeout_ms) {
		if (!thread.joinable() || already_tried_to_join) {
			return false;
		}
		already_tried_to_join = true;
		// ZoneScoped;
		
		{
			TracyMessageL ("Locking mutexes to request I/O thread to join...");
			EnqueueScope l (*this);
			
			l->join_requested = true;
			TracyMessageL ("Requesting join");
		}
		
		// Approximate
		uint32_t elapsed_ms = 0;
		const uint32_t sleep_interval = 200;
		
		while (elapsed_ms < timeout_ms) {
			// We'll always need to sleep once, so just do that first.
			
			this_thread::sleep_for (milliseconds (sleep_interval));
			elapsed_ms += sleep_interval;
			
			cerr << "Requesting I/O thread join" << endl;
			const auto l = m_mutex.lock ();
			if (! l->is_running) {
				thread.join ();
				cerr << "Joined I/O thread" << endl;
				return true;
			}
		}
		
		return false;
	}
	
	IoThreadMetrics metrics () {
		IoThreadMetrics m;
		const auto l = m_mutex.lock ();
		
		m = l->metrics;
		
		m.queue_length = l->consumed_inputs.delta_log_queue.size ();
		return m;
	}
	
	optional <SystemInfo> get_system_info () {
		ZoneScoped;
		
		auto l = m_mutex.lock_mut ();
		return l->system_info;
	}
	
	Wifi::WifiLayers get_wifi_config () {
		ZoneScoped;
		
		auto l = m_mutex.lock_mut ();
		return l->wifi_config;
	}
	
private:
	// Synchronously writes the log line
	
	bool write_delta_line (const DeltaLogLine & line) {
		ZoneScoped;
		TimerScoped _t (*this);
		
		// I don't really like Qt here but it's copy-pasted from logger.cpp
		
		QDir ().mkpath (QString::fromUtf8 (QByteArray::fromStdString ((line.file_path))));
		QFile f (QString::fromUtf8 (QByteArray::fromStdString (line.file_path + "/" + line.file_name)));
		
		bool success = true;
		success = success && f.open (QFile::WriteOnly | QFile::Append);
		
		if (! success) {
			return success;
		}
		
		success = success && (f.write (line.line.c_str (), line.line.size ()) != -1);
		success = success && (f.write (QByteArray ("\n")) != -1);
		
		return success;
	}
	
	Wifi::WifiLayers get_wifi_config_sync () {
		return Wifi::WifiLayers {
			string_from_file (cfg.sdcard_config_path + "/wifi.json"),
			string_from_file ("wifi-qr.json"),
		};
	}
};

IoThread::Impl::Impl (IoThreadConfig c):
	cfg (c)
{
	if (c.start_thread) {
		thread = std::thread(&IoThread::Impl::task, this);
	}
}

void IoThread::Impl::task () {
	const bool simulate_hang_on_exit = false;
	
	tracy::SetThreadName ("SD card I/O");
	ZoneScopedN ("IoThread::Impl::task");
	
	TracyMessageL ("Starting I/O thread");
	
	while (true) {
		ConsumedInputs consumed_inputs;
		
		int64_t virtualert_pid = 0;
		
		{
			// Wait for condvar to trigger
			
			{
				ZoneScopedN ("Waiting on condvar");
				unique_lock condvar_lock (condvar_mutex);
				condvar.wait_for (condvar_lock, chrono::milliseconds (60000));
			}
			
			auto l = m_mutex.lock_mut ();
			
			if (l->join_requested) {
				TracyMessageL ("Worker thread saw join request, exiting...");
				if (! simulate_hang_on_exit) {
					l->is_running = false;
				}
				break;
			}
			
			// Move all consumed data we'll need
			
			std::swap (consumed_inputs, l->consumed_inputs);
			
			// Copy all reusable data we'll need
			
			virtualert_pid = l->virtualert_pid;
			
			TracyPlot ("delta_log_queue.size ()", (int64_t)l->consumed_inputs.delta_log_queue.size ());
		}
		
		// The lock is now released, so it's safe to do I/O
		
		if (const auto log_cfg = consumed_inputs.log_cfg) {
			LogDeleter::delete_old_logs (*log_cfg);
		}
		
		auto & delta_log_queue = consumed_inputs.delta_log_queue;
		const bool any_logs_to_write = ! delta_log_queue.empty ();
		bool last_write_succeeded = true;
		uint32_t new_write_failures = 0;
		while (! delta_log_queue.empty ()) {
			const auto line = std::move (delta_log_queue.front ());
			delta_log_queue.pop ();
			
			if (write_delta_line (line)) {
				last_write_succeeded = true;
			}
			else {
				new_write_failures += 1;
				last_write_succeeded = false;
			}
		}
		
		if (any_logs_to_write) {
			SystemInfo si (cfg.sdcard_data_path, virtualert_pid);
			const auto wifi_config = get_wifi_config_sync ();
			simulate_io_slowdown (cfg);
			auto l = m_mutex.lock_mut ();
			l->system_info = std::move (si);
			l->wifi_config = std::move (wifi_config);
			l->metrics.write_failures += new_write_failures;
			l->metrics.last_write_succeeded = last_write_succeeded;
		}
		
		FrameMarkNamed ("SD card I/O");
	}
	
	TracyMessageL ("I/O thread exiting...");
}

bool IoThread::Impl::enqueue_delta_line (DeltaLogLine && line) 
{
	if (!cfg.start_thread) {
		return false;
	}

	EnqueueScope l (*this);
	
	auto & q = l->consumed_inputs.delta_log_queue;
	
	q.push (line);
	//TracyMessageL ("Pushed delta log line");
	
	while (q.size () > cfg.max_queue_size) {
		q.pop ();
	}
	
	TracyPlot ("delta_log_queue.size ()", (int64_t)q.size ());
	
	return true;
}

void IoThread::Impl::enqueue_delete_old_logs (const LogDeleter::Config & lc)
{
	EnqueueScope l (*this);
	
	l->consumed_inputs.log_cfg = lc;
}

IoThread::IoThread (IoThreadConfig cfg):
	p_impl (make_unique <Impl> (cfg))
{}

IoThread::~IoThread () = default;

// The move here doesn't improve performance, I just thought I'd try it out

bool IoThread::enqueue_delta_line (DeltaLogLine && line) {
	return p_impl->enqueue_delta_line (std::move (line));
}

void IoThread::enqueue_delete_old_logs (const LogDeleter::Config & cfg) {
	p_impl->enqueue_delete_old_logs (cfg);
}

void IoThread::set_virtualert_pid (int64_t pid) {
	p_impl->set_virtualert_pid (pid);
}

bool IoThread::join (uint32_t timeout_ms) {
	return p_impl->join (timeout_ms);
}

IoThreadMetrics IoThread::metrics () {
	return p_impl->metrics ();
}

optional <SystemInfo> IoThread::get_system_info () {
	return p_impl->get_system_info ();
}

Wifi::WifiLayers IoThread::get_wifi_config () {
	return p_impl->get_wifi_config ();
}

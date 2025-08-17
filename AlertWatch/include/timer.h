#pragma once

#include <set>
#include <mutex>
#include <chrono>
#include <functional>
#include <thread>
#include <condition_variable>
#include <memory>
#include <atomic>

struct Timer2 {
	std::chrono::milliseconds m_duration;
	std::function<void ()> m_callback;
	bool m_repeat;
	std::chrono::steady_clock::time_point m_start;

	Timer2 (std::chrono::milliseconds duration, bool repeat, std::function<void ()> callback)
		: m_duration (duration),
		  m_callback (callback),
		  m_repeat (repeat),
		  m_start (std::chrono::steady_clock::now () + duration) {
	}
};

using TIMER = std::shared_ptr<Timer2>;

struct CompareTimers {
	bool operator() (const TIMER &lhs, const TIMER &rhs) const {
		return lhs->m_start < rhs->m_start;
	}
};

class TimerManager {
	std::multiset<TIMER, CompareTimers> m_timers;
	std::mutex m_mtx;
	std::condition_variable m_cv;
	std::atomic<bool> m_running = true;

public:
	TimerManager () {
		std::thread ([this] {
			while (m_running) {
				std::unique_lock<std::mutex> lock (m_mtx);
				if (m_timers.empty ()) {
					m_cv.wait (lock);
				} else {
					auto it = m_timers.begin ();
					auto now = std::chrono::steady_clock::now ();
					if ((*it)->m_start <= now) {
						(*it)->m_callback ();
						m_timers.erase (it);
						if ((*it)->m_repeat) {
							(*it)->m_start = now + (*it)->m_duration;
							m_timers.insert ((*it));
						}
					} else {
						m_cv.wait_until (lock, (*it)->m_start);
					}
				}
			}
		}).detach ();
	}

	~TimerManager () {
		m_running = false;
		m_cv.notify_one ();
	}

	template <typename Func, typename... Args>
	TIMER startTimer (int ms, bool repeat, Func &&f, Args &&...args) {
		TIMER timer = std::make_shared<Timer2> (
			std::chrono::milliseconds (ms),
			repeat,
			std::bind (std::forward<Func> (f), std::forward<Args> (args)...));
		std::unique_lock<std::mutex> lock (m_mtx);
		m_timers.insert (timer);
		m_cv.notify_one ();
		return timer;
	}

	void removeTimer (TIMER timer) {
		std::lock_guard<std::mutex> lock (m_mtx);
		m_timers.erase (timer);
	}

	bool checkTimer (TIMER timer) {
		std::lock_guard<std::mutex> lock (m_mtx);
		return m_timers.find (timer) != m_timers.end ();
	}

	bool restartTimer (TIMER timer) {
		std::lock_guard<std::mutex> lock (m_mtx);
		auto it = m_timers.find (timer);
		if (it != m_timers.end ()) {
			m_timers.erase (it);
			(*it)->m_start = std::chrono::steady_clock::now () + (*it)->m_duration;
			m_timers.insert (*it);
			m_cv.notify_one ();
			return true;
		}
		return false;
	}
};
#pragma once

#include <stdint.h>

#include <QString>

#include "logger_fwd.h"

// `VirtuSense::TimeZone` confuses Qt's MOC on Persee 1

namespace VirtuSense {
namespace TimeZone {
	enum class SetResult {
		DidOurBest,
		Failed,
		DidNothing,
	};
	
	struct Setter {
		uint32_t failure_count = 0;
		
		SetResult set (const Logger & logger, const QString & tz);
		
	private:
		QString last_time_zone_set;
	};
}
}

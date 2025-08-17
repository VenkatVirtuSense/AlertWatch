#pragma once

#include <stdint.h>

struct DayLogger;
struct IoThread;

namespace VirtuSense { namespace Speaker {
	enum class EError {
		Ok,
        SetSinkMuteFail
	};
	
	EError setup (IoThread &, const DayLogger &);
} }

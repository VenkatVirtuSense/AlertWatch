#include "microphone.h"

#include "io-thread.h"
#include "logger.h"

namespace VirtuSense::Microphone {
	EError setup (IoThread &, const DayLogger &, const Settings &) {
		// Persee Pluses don't need any special mic setup yet
		return EError::Ok;
	}
}

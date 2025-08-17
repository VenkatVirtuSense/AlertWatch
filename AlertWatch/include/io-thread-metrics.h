#pragma once

#include <stdint.h>

#include "histogram.h"

// Statistics we can use to detect I/O problems

struct IoThreadMetrics {
	// How many I/O ops are queued up right now? It should be 0 or 1.
	int32_t queue_length = 0;
	
	// Microseconds per operation, smoothed exponentially
	int64_t us_per_op_smoothed = -1;
	
	int64_t write_failures = 0;
	bool last_write_succeeded = true;
	
	// Microseconds
	MetricHistogram ops_histo;
};


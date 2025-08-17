#pragma once

#include <stdint.h>
#include <cstddef>
#include <vector>

// A cumulative histogram for metrics such as I/O latency, network latency,
// etc.
// Based on https://prometheus.io/docs/practices/histograms/
// See also https://www.robustperception.io/why-are-prometheus-histograms-cumulative

// 1 s - Every request that takes <= 1 second
// 2 s - Every request that takes <= 2 seconds, even if it's in the previous bucket
// 4 s - Every request that takes <= 4 seconds, including the previous 2
// +Inf - Every request, even cancelled requests.

// Cumulative buckets could be useful if we wanted to split and merge buckets
// at run-time, but I couldn't find any evidence that this can be done
// correctly.

// Prometheus uses double floats for everything, but I don't like floats
// so I'll just use i64 and treat the infinity bucket as special.

struct MetricHistogramBucket {
	uint64_t thresh = 0;
	uint64_t count = 0;
};

struct MetricHistogram {
	// Adds a new bucket. Buckets must be added in ascending order.
	// Adding a bucket clears all counters
	
	void add_bucket (uint64_t thresh);
	void clear ();
	
	// Lets a caller have a read-only view of the buckets
	
	// Add one for the infinity bucket
	size_t get_bucket_count () const;
	
	MetricHistogramBucket read_cumulative_bucket (size_t index) const;
	uint64_t get_inf_count () const;
	
	void add_sample (uint64_t value);
	void add_inf_sample ();
	
private:
	// The buckets might or might not be cumulative internally
	std::vector <MetricHistogramBucket> buckets;
	uint64_t inf_count = 0;
};

#include "histogram.h"

using namespace std;

void MetricHistogram::add_bucket (uint64_t thresh) {
	if (buckets.empty () || thresh > buckets [buckets.size () - 1].thresh) {
		buckets.push_back (MetricHistogramBucket {
			thresh,
			0,
		});
	}
	
	clear ();
}

void MetricHistogram::clear () {
	for (auto & bucket: buckets) {
		bucket.count = 0;
	}
	inf_count = 0;
}

size_t MetricHistogram::get_bucket_count () const {
	return buckets.size ();
}

MetricHistogramBucket MetricHistogram::read_cumulative_bucket (size_t index) const {
	return buckets [index];
}

uint64_t MetricHistogram::get_inf_count () const {
	return inf_count;
}

void MetricHistogram::add_sample (uint64_t value) {
	for (auto & bucket: buckets) {
		if (value <= bucket.thresh) {
			bucket.count += 1;
		}
	}
	
	inf_count += 1;
}

void MetricHistogram::add_inf_sample () {
	inf_count += 1;
}

#pragma once

#include <stdint.h>
#include <string>

struct FpsLogResult {
	FpsLogResult ();
	// If this is false, other fields and methods are undefined
	bool any_frames () const;
	int64_t avg_us_per_frame () const;
	
	int32_t frames;
	int64_t start_time;
	int64_t end_time;
};

struct ElapsedTimeInfo {
	ElapsedTimeInfo ();
	
	bool any_frames () const;
	int64_t avg_us_per_frame () const;
	
	int32_t frames;
	int64_t total;
};

// Use this if every line is a millisecond timestamp,
// e.g. 0, 33, 67, 100, 133, 167, 200

FpsLogResult read_fps_log (const std::string & filename);

// Use this if every line is a microsecond elapsed time,
// e.g. 33000, 33001, 33000

ElapsedTimeInfo read_elapsed_time_log (const std::string & filename);

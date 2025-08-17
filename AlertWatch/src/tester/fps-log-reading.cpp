#include "tester/fps-log-reading.h"

#include <fstream>

using namespace std;

FpsLogResult::FpsLogResult ():
	frames (0)
{}

bool FpsLogResult::any_frames () const {
	return frames > 0;
}

int64_t FpsLogResult::avg_us_per_frame () const {
	if (any_frames ()) {
		return ((end_time - start_time) * 1000) / frames;
	}
	else {
		return -1;
	}
}

FpsLogResult read_fps_log (const string & filename) {
	FpsLogResult result;
	
	ifstream f;
	f.open (filename, ifstream::binary);
	
	while (true) {
		string line;
		
		getline (f, line);
		
		if (line.empty ()) {
			break;
		}
		
		const int64_t time = stoi (line);
		
		if (result.frames == 0) {
			result.start_time = time;
		}
		result.end_time = time;
		result.frames += 1;
	}
	
	return result;
}

ElapsedTimeInfo::ElapsedTimeInfo ():
	frames (0),
	total (0)
{
	//
}

bool ElapsedTimeInfo::any_frames () const {
	return frames > 0;
}

int64_t ElapsedTimeInfo::avg_us_per_frame () const {
	if (any_frames ()) {
		return (total) / frames;
	}
	else {
		return -1;
	}
}

ElapsedTimeInfo read_elapsed_time_log (const string & filename) {
	ElapsedTimeInfo result;
	
	ifstream f;
	f.open (filename, ifstream::binary);
	
	while (true) {
		string line;
		
		getline (f, line);
		
		if (line.empty ()) {
			break;
		}
		
		const int64_t time = stoi (line);
		
		result.frames += 1;
		result.total += time;
	}
	
	return result;
}

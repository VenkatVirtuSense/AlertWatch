#ifndef ALERT_WATCH_DELTA_FILTER_H
#define ALERT_WATCH_DELTA_FILTER_H

#include <map>
#include <string>

// I'm using regular C++17 here, because I want to share the code with
// the config server and possibly VirtuAlert.
// In AlertWatch I'll convert from QString to std::string. -- Troy

// DeltaFilter is schema-agnostic.
// The only difference between FullState and DeltaState
// is to the caller.

typedef std::map <std::string, std::string> FullState;
typedef std::map <std::string, std::string> DeltaState;

struct DeltaFilter {
	FullState last_state;
	
	void reset ();
	
	DeltaState encode_delta (const FullState & new_state);
	FullState decode_delta (const DeltaState & new_delta);
	
	static std::string state_to_csv (const DeltaState & state);
};

#endif

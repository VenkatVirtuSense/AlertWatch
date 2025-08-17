#include "delta-filter.h"

#include <iostream>
#include <sstream>

using std::cerr;
using std::cout;
using std::endl;
using std::map;
using std::string;
using std::stringstream;

FullState last_state;

void DeltaFilter::reset () {
	last_state.clear ();
}

DeltaState DeltaFilter::encode_delta (const FullState & new_state) {
	DeltaState result;
	
	for (const auto & pair: new_state) {
		const auto iter_last = last_state.find (pair.first);
		
		if (iter_last == last_state.end ()) {
			// New field appeared, add it to everything
			result [pair.first] = pair.second;
			last_state [pair.first] = pair.second;
		}
		else {
			// Field was already known.
			// Did it change?
			
			if (pair.second == iter_last->second) {
				// Didn't change, leave it out of the delta
			}
			else {
				//cerr << "Field '" << pair.first << "' changed from '" << last_state.at (pair.first) << "' to '" << pair.second << "'" << endl;
				// Changed, add it to the delta and update it
				result [pair.first] = pair.second;
				last_state [pair.first] = pair.second;
			}
		}
		
		// iter_last is now invalid
	}
	
	return result;
}

FullState DeltaFilter::decode_delta (const DeltaState & new_delta) {
	encode_delta (new_delta);
	return last_state;
}

string DeltaFilter::state_to_csv (const DeltaState & state) {
	stringstream ss;
	
	bool first = true;
	
	for (const auto & pair: state) {
		if (first) {
			first = false;
		}
		else {
			ss << ", ";
		}
		
		ss << pair.first << ", " << pair.second;
	}
	
	return ss.str ();
}

// These would be implemented by the caller
struct CallerState {
	string calendar_time;
	string monotonic_time;
	string on_off_cmd;
	
	FullState to_state_map () const {
		FullState result;
		result ["calendar_time"] = calendar_time;
		result ["monotonic_time"] = monotonic_time;
		result ["on_off_cmd"] = on_off_cmd;
		
		return result;
	}
	
	CallerState from_state_map (const FullState & state) {
		CallerState result;
		result.calendar_time = state.at ("calendar_time");
		result.monotonic_time = state.at ("monotonic_time");
		result.on_off_cmd = state.at ("on_off_cmd");
		
		return result;
	}
};

int test_delta_filter () {
	CallerState input_states [] = {
		CallerState { "12:00", "0", "on" },
		CallerState { "12:01", "1", "on" },
		CallerState { "12:02", "2", "on" },
	};
	
	{
		cout << "Input states:" << endl;
		for (const auto & input_state: input_states) {
			const FullState fs = input_state.to_state_map ();
			
			cout << DeltaFilter::state_to_csv (fs) << endl;
		}
		
	}
	cout << endl;
	{
		DeltaFilter filter;
		cout << "Delta states:" << endl;
		for (const auto & input_state: input_states) {
			const FullState fs = input_state.to_state_map ();
			const DeltaState ds = filter.encode_delta (fs);
			
			cout << DeltaFilter::state_to_csv (ds) << endl;
		}
	}
	cout << endl;
	{
		DeltaFilter encode_filter;
		DeltaFilter decode_filter;
		
		cout << "Roundtrip:" << endl;
		for (const auto & input_state: input_states) {
			const FullState fs = input_state.to_state_map ();
			
			const DeltaState ds = encode_filter.encode_delta (fs);
			
			const FullState roundtripped = decode_filter.decode_delta (ds);
			
			cout << DeltaFilter::state_to_csv (roundtripped) << endl;
		}
	}
	
	return 0;
}

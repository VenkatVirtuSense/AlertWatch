#pragma once

#include <cstdint>
#include <optional>
#include <string>

struct Hang {
	const char * from;
	const char * to;
	int64_t duration_ms;
};

struct Checkpoint {
	int64_t instant_ms;
	// Static lifetime, MUST be a string literal
	const char * name;
};

// For issue 3N5J3XAM, AlertWatch hangs with unknown cause

struct HangChecker {
	// `name` MUST have a static lifetime, i.e. it must be a string literal
	// in the source code, not a std::string or anything allocated at runtime.
	std::optional <Hang> update (int64_t instant_ms, const char * name);
	std::optional <Hang> update (Checkpoint c);
	
	std::optional <Checkpoint> last_checkpoint;
};

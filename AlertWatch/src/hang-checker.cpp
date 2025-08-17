#include "hang-checker.h"

using namespace std;

optional <Hang> HangChecker::update (int64_t instant_ms, const char * name) {
	return update (Checkpoint {
		instant_ms,
		name,
	});
}

optional <Hang> HangChecker::update (Checkpoint c) {
	if (! last_checkpoint) {
		last_checkpoint = c;
		return nullopt;
	}
	
	optional <Hang> hang_opt;
	
	const auto dur_ms = c.instant_ms - last_checkpoint->instant_ms;
	if (dur_ms >= 4500) {
		hang_opt = Hang {
			last_checkpoint->name,
			c.name,
			dur_ms,
		};
	}
	
	last_checkpoint = c;
	return hang_opt;
}

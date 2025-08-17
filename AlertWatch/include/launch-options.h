#pragma once

// Documented in main.cpp so I can change the comments without recompiling
// everything.

struct LaunchOptions {
	bool crash_recovery;
	bool just_crashed;
	
	LaunchOptions ();
};

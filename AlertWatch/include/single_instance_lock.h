#pragma once

#include <optional>

class Logger;

// Uses flock, which is Linux-specific.
// We'll have to dummy this out if we want a Windows port
struct FileLock {
	int fd = -1;
	
	// Linux will release these locks
	// automatically when the AlertWatch process exits. But to be
	// safe, we clean it up anyway.
	
	~FileLock ();
	
	FileLock (const FileLock &) = delete;
	FileLock & operator = (const FileLock &) = delete;
	
	FileLock (FileLock &&);
	void operator = (FileLock &&);
	
	static std::optional <FileLock> create (Logger &, const char * file_to_lock);
	
private:
	explicit FileLock (int fd);
};

#include "single_instance_lock.h"

#include <thread>

#include <fcntl.h>
#include <sys/file.h>
#include <sys/types.h>
#include <unistd.h>

#include "logger.h"

using namespace std;

FileLock::~FileLock () {
	if (fd != -1) {
		flock (fd, LOCK_UN);
		close (fd);
	}
	fd = -1;
}

optional <FileLock> FileLock::create (
	Logger & logger, 
	const char * file_to_lock
) {
	int fd = -1;
	fd = open (file_to_lock, O_WRONLY | O_CREAT, S_IWUSR);
	if (fd == -1) {
		return nullopt;
	}
	
	bool got_lock = false;
	
	for (uint32_t i = 0; i < 30; i++) {
		if (flock (fd, LOCK_EX | LOCK_NB) == 0) {
			logger.write_line ("JU7HEOLQ `flock` succeeded.");
			got_lock = true;
			break;
		}
		
		if (errno != EWOULDBLOCK) {
			logger.write_line ("WQ64MX35 `flock` threw unknown error, giving up");
			return nullopt;
		}
		
		if (i == 0) {
			logger.write_line ("HTZZHR5O `flock` threw EWOULDBLOCK, sleeping");
		}
		this_thread::sleep_for (chrono::milliseconds (1000));
	}
	
	if (! got_lock) {
		logger.write_line ("LLQFT4EK Gave up on `flock`");
	}
	
	return FileLock {
		fd
	};
}

FileLock::FileLock (FileLock && x) {
	this->fd = x.fd;
	x.fd = -1;
}

void FileLock::operator = (FileLock && x) {
	this->fd = x.fd;
	x.fd = -1;
}

FileLock::FileLock (int fd):
	fd (fd)
{}

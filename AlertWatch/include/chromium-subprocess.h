#pragma once
#include "io-thread.h"
#include "logger.h"

#include <memory>
#include <string>

namespace ChromiumSubprocess {

struct Settings;

class Controller {
public:
	Controller (const Settings &, IoThread &, const DayLogger &);
	~Controller ();
	
	bool subprocess_is_running () const;
	void set_url (const std::string & url, int64_t now_ms);
	std::string get_url () const;
	
private:
	struct Impl;
	
	std::unique_ptr <Impl> p_impl;
};

int test ();

}

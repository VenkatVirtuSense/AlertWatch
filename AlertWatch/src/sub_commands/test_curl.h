#pragma once

namespace VirtuSense::Subcommands {
	// Tries to contact example.com using libcurl, although it
	// doesn't use the same QtCurl wrapper as AlertWatch itself does, because it would
	// add lots of boilerplate code.
	
	int test_curl ();
}

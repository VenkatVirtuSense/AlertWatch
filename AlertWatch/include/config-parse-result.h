#pragma once

#include <string>

#include <QVector>

struct ConfigParseResult {
	// This must be true before reading from WatchdogConfig
	bool valid;
	// This must be true for the versioned config
	// If the config is not valid, complete is false.
	bool complete;
	// If valid is false, this contains the names of invalid fields
	QVector <std::string> errors;
	
	ConfigParseResult ();
};

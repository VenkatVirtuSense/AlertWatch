#pragma once

#include <string>

#include "microphone.h"
#include "speaker.h"

struct ErrorCodes {
	bool astra_bad = false;
	bool v4l2_loopback_missing = false;
	VirtuSense::Microphone::EError microphone = VirtuSense::Microphone::EError::Ok;
	VirtuSense::Speaker::EError speaker = VirtuSense::Speaker::EError::Ok;
	bool cert_install_failed = false;
	
	// Check all codes and return the most important one
	std::string compute () const;
};

#include "error-codes.h"

using namespace std;

string ErrorCodes::compute () const {
	using MicrophoneError = VirtuSense::Microphone::EError;
	
	if (cert_install_failed) {
		return "RV4RUPDE";
	}
	else if (astra_bad) {
		return "K66AO2GZ";
	}
	else if (v4l2_loopback_missing) {
		return "DDXKE2ZQ";
	}
	switch (microphone) {
		case MicrophoneError::Ok:
			break;
		case MicrophoneError::ImpossibleState:
			return "UKYJBEAN";
		case MicrophoneError::MicrophoneNotConnected:
			return "7YVXMVPO";
		case MicrophoneError::EchoNotCanceled:
			return "6QW36T3Y";
		case MicrophoneError::DefaultSourceNotSet:
			return "2A7RB6VM";
		case MicrophoneError::VolumeNotSet1:
			return "4MIOVPD2";
		case MicrophoneError::VolumeNotSet2:
			return "BINYOXBC";
	}
	
	return "";
}

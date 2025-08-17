#pragma once

#include <stdint.h>

struct DayLogger;
struct IoThread;

// Microphone initialization stuff needed for video calling
// Currently only implemented on NUCs, for Kinect microphones

namespace VirtuSense { namespace Microphone {
	enum class EError {
		Ok,
		ImpossibleState,
		MicrophoneNotConnected,
		EchoNotCanceled,
		DefaultSourceNotSet,
		VolumeNotSet1,
		VolumeNotSet2,
		DefaultUnmuteNotSet
	};
	
	struct Settings {
		uint32_t expected_volume = 131072;
	};
	
	EError setup (IoThread &, const DayLogger &, const Settings &);
} }

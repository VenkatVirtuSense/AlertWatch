#pragma once

#include <AL/al.h>
#include <AL/alc.h>
#include "io-thread.h"
#include "logger.h"

#include <mutex>
#include <optional>
#include <unordered_map>

using namespace std;

// Need: 
// settings_update_failed
// no_settings_applied
// remove_usb_failed
// copy_directory_successed
// copy_directory_failed

enum class EAudio {
	none_audio,
	everything_complete,
	system_updating,
	no_changes_applied,
	remove_usb,
	retrieving_logs,
	settings_applied,
	update_complete,
	update_failed,
	usb_updater_detected
};

struct AudioLoadParams {
	EAudio code;
	string audio_name;
};

class AudioPlayer {
public:
	AudioPlayer (IoThread & input_io_thread, const DayLogger & healthcheck_logger);
	~AudioPlayer ();
	
	void PlayAudio (EAudio enum_audio);

	// Not clonable
	AudioPlayer (AudioPlayer &) = delete;
	// Not movable
	AudioPlayer (AudioPlayer &&) = delete;
	// Not assignable
	void operator= (const AudioPlayer &) = delete;
	void operator= (AudioPlayer &&) = delete;
protected:
	IoThread & io_thread;
	const DayLogger & logger;
private:
	ALCdevice * device;
	ALCcontext * context;
	ALuint source;
	ALuint buffer;
	unordered_map <EAudio, ALuint> audio_buffers;

	std::mutex m_mutex;

	const string audio_file_path = "installed-version/Alert/Audios/";
	const string language_code = "en-US";
	const int timeout_sec = 5;

	optional<ALuint> PrepareBuffer(const string & audio_name);
	ALenum ToAlFormat(int channels, int samples);

	string EAudio_to_string (const EAudio & eaudio) {
		switch(eaudio) {
			case EAudio::none_audio: return "none_audio";
			case EAudio::everything_complete: return "everything_complete";
			case EAudio::system_updating: return "system_updating";
			case EAudio::no_changes_applied: return "no_changes_applied";
			case EAudio::remove_usb: return "remove_usb";
			case EAudio::retrieving_logs: return "retrieving_logs";
			case EAudio::settings_applied: return "settings_applied";
			case EAudio::update_complete: return "update_complete";
			case EAudio::update_failed: return "update_failed";
			case EAudio::usb_updater_detected: return "usb_updater_detected";
			default: return "Unknown";
    	}
	};
};
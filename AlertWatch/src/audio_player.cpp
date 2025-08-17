#include "audio_player.h"

#include <iostream>
#include <math.h>
#include <sstream>
#include <thread>
#include <vector>
#include "3rdparty/stb_vorbis.c"

AudioPlayer::AudioPlayer(
	IoThread & input_io_thread, const DayLogger & audio_logger
) : io_thread (input_io_thread), 
	logger(audio_logger)
{
	device = alcOpenDevice(NULL);
	if (!device) {
		logger.line(io_thread, "AW AudioPlayer Error: failed to open device");
		return;
	}

	context = alcCreateContext(device, NULL);
	if (!alcMakeContextCurrent(context)) {
		logger.line(io_thread, "AW AudioPlayer Error: failed to generate context");
		return;
	}

	alGenSources((ALuint)1, &source);
	alSourcef(source, AL_PITCH, 1);
	alSourcef(source, AL_GAIN, 0.0);
	alSource3f(source, AL_POSITION, 0, 0, 0);
	alSource3f(source, AL_VELOCITY, 0, 0, 0);
	alSourcei(source, AL_LOOPING, AL_FALSE);
	
	if (alGetError() != AL_NO_ERROR) {
		logger.line(io_thread, "AW AudioPlayer Error: failed to generate sources");
		return;
	}	

	bool all_loaded_so_far = true;
	AudioLoadParams params[] {
		{EAudio::no_changes_applied, "ogg/no_changes_applied.ogg"},
		{EAudio::everything_complete, "ogg/everything_complete.ogg"},
		{EAudio::system_updating, "ogg/system_updating.ogg"},
		{EAudio::remove_usb, "ogg/remove_usb.ogg"},
		{EAudio::retrieving_logs, "ogg/retrieving_logs.ogg"},
		{EAudio::settings_applied, "ogg/settings_applied.ogg"},
		{EAudio::update_complete, "ogg/update_complete.ogg"},
		{EAudio::update_failed, "ogg/update_failed.ogg"},
		{EAudio::usb_updater_detected, "ogg/usb_updater_detected.ogg"},
	};

	for (const auto & pair: params) {
		const auto buffer_opt = PrepareBuffer(pair.audio_name);
		
		all_loaded_so_far &= buffer_opt.has_value ();
		if (buffer_opt) {
			audio_buffers[pair.code] = *buffer_opt;
		}
	}

	if (!all_loaded_so_far) {
		logger.line(io_thread, "ERROR! AW Audio player can not be initialized, check audio file!");
	}
}

AudioPlayer::~AudioPlayer() {
	alDeleteSources(1, &source);
	alDeleteBuffers(1, &buffer);

	device = alcGetContextsDevice(context);
	alcMakeContextCurrent(NULL);
	alcDestroyContext(context);
	alcCloseDevice(device);
}

void AudioPlayer::PlayAudio(EAudio enum_audio) {
	lock_guard mlock(m_mutex);

	// If there is an audio playing, wait until it is finished
	int source_state;
	alGetSourcei(source, AL_SOURCE_STATE, &source_state);
	auto start_time = chrono::steady_clock::now();
	while (source_state == AL_PLAYING) {
		auto current_time = chrono::steady_clock::now();
		auto duration = chrono::duration_cast<chrono::seconds>(current_time - start_time);
		if (duration.count() > timeout_sec) {
			logger.line(io_thread, "AW AudioPlayer PlayAudio: Timeout reached, stopping playback loop.");
			alSourceStop(source);
			break;
		}

		this_thread::sleep_for (chrono::milliseconds (50));
		alGetSourcei(source, AL_SOURCE_STATE, &source_state);
	};
	
	alSourcef(source, AL_GAIN, 0.4);
	const auto iter = audio_buffers.find(enum_audio);
	if (iter != audio_buffers.end()) {
		alSourcei(source, AL_BUFFER, (*iter).second);
	}
	const auto e = alGetError();
	if (e != AL_NO_ERROR) {
		ostringstream error_message;
		error_message<< "AW AudioPlayer Error: failed to play audio "<<EAudio_to_string (enum_audio)<<" Error code: "<<e;
		logger.line(io_thread, error_message.str());
		return;
	}

	alSourcePlay(source);
}

ALenum AudioPlayer::ToAlFormat(int channels, int samples) {
	bool stereo = (channels > 1);
	switch (samples) {
		case 16:
			if (stereo) {
				return AL_FORMAT_STEREO16;
			} else {
				return AL_FORMAT_MONO16;
			}
		case 8:
			if (stereo) {
				return AL_FORMAT_STEREO8;
			} else {
				return AL_FORMAT_MONO8;
			}
		default:
			return -1;
	}
}

optional<ALuint> AudioPlayer::PrepareBuffer (const string & audio_name) {
	const string language_and_name = language_code + "/" + audio_name;
	const string path = audio_file_path + language_and_name;

	int channels = 2;
	int sample_rate = 44100;
	
	// Make our own buffer so we can add wake-up stuff if we need.
	vector<int16_t> pcm_buffer;
	ssize_t samples_decoded = 0;
	size_t wakeup_samples = 0;
	const double wakeup_freq = 10.0;
	const double wakeup_amp = 0.1;
	
	// if (enable_wakeup_hack) {
	// 	// For NUCs, add 200 ms before all audio to work around the speaker bug.
	// 	wakeup_samples = sample_rate * 200 / 1000;
	// }
	
	{
		int16_t * pcm = nullptr;
		samples_decoded = stb_vorbis_decode_filename (path.c_str(), &channels, &sample_rate, &pcm);
		if (samples_decoded < 0) {
			if (pcm != nullptr) {
				free (pcm);
			}
			ostringstream error_message;
			error_message<< "AW AudioPlayer Error: failed to load "<<path;
			logger.line(io_thread, error_message.str());
			return nullopt;
		}
		
		pcm_buffer.resize ((samples_decoded + wakeup_samples) * channels);
		
		for (size_t i = 0; i < wakeup_samples; i++) {
			// Don't worry about fade-out because the number of samples happens to be
			// an exact integer number of cycles. (although this means the derivative
			// is not continuous.
			// Also don't worry about dithering because, nobody's gonna hear it anyway.
			
			const double pi = 3.14159;
			const double tau = 2.0 * pi;
			
			// Generate a sine wave to wake up the buggy speakers plugged into the NUCs.
			const double wakeup_wave = sin((double)i * tau * wakeup_freq / sample_rate);
			
			// Use an envelope to avoid clicks
			const double wakeup_env = sin((double)i * pi / wakeup_samples);
			
			int16_t value = wakeup_wave * wakeup_env * (65535.0 * 0.5) * wakeup_amp;
			
			// Write each sample twice for interleaved stereo
			pcm_buffer[i * 2 + 0] = value;
			pcm_buffer[i * 2 + 1] = value;
		}
		
		for (size_t i = 0; i < samples_decoded * channels; i++) {
			pcm_buffer[wakeup_samples * channels + i] = pcm[i];
		}
		
		// stb_vorbis will allocate for us but we must free the buffer.
		free(pcm);
	}
	
	// Only using 16-bit for Vorbis.
	// Vorbis encodes stereo difference so if the original sound is mono it shouldn't matter
	// if it's stereo. It'll use some extra RAM since we decode at launch.
	// We can make this accept more formats later if we need.
	// Opus is also a nice option.
	
	ALuint buffer = 0;
	alGenBuffers(1, &buffer);
	if (alGetError() != AL_NO_ERROR) {
		logger.line(io_thread, "AW AudioPlayer Error: failed to generate buffers");
		return nullopt;
	}
	
	alBufferData(buffer, ToAlFormat(channels, 16), (const char *)pcm_buffer.data(), (samples_decoded + wakeup_samples) * channels * sizeof(int16_t), sample_rate);
	if (alGetError() != AL_NO_ERROR) {
		logger.line(io_thread, "AW AudioPlayer Error: failed to fill the buffer with data");
		alDeleteBuffers(1, &buffer);
		return nullopt;
	}
	
	return buffer;
}
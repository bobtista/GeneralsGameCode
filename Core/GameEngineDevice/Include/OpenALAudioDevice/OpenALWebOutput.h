#pragma once

#include <AL/alc.h>
#include <AL/alext.h>
#include <atomic>
#include <cstdint>
#include <memory>
#include <thread>

// Plays an OpenAL Soft loopback device in the browser. A thread renders the mix into a ring buffer in shared memory and
// an audio worklet on the page reads it.
class OpenALWebOutput
{
public:
	static constexpr int DefaultSampleRate = 48000;

	static std::unique_ptr<OpenALWebOutput> start(ALCdevice *device, int sampleRate);
	~OpenALWebOutput();
	OpenALWebOutput(const OpenALWebOutput &) = delete;
	OpenALWebOutput &operator=(const OpenALWebOutput &) = delete;

	// The worklet reads this layout, so the counters come first and the samples follow.
	struct Ring
	{
		std::atomic<uint32_t> written{0};
		std::atomic<uint32_t> read{0};
		uint32_t capacityFrames = 0;
		uint32_t channels = 2;
	};

private:
	OpenALWebOutput() = default;
	void render();

	ALCdevice *m_device = nullptr;
	LPALCRENDERSAMPLESSOFT m_renderSamples = nullptr;
	Ring *m_ring = nullptr;
	float *m_samples = nullptr;
	int m_id = 0;
	std::atomic<bool> m_stop{false};
	std::thread m_thread;
};

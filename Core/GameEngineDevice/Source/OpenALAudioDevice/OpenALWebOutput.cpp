#include "OpenALAudioDevice/OpenALWebOutput.h"

#include <emscripten/emscripten.h>
#include <chrono>
#include <cstdlib>
#include <new>

namespace
{

// A power of two keeps the frame counters valid across their 32-bit wrap.
constexpr uint32_t RingFrames = 4096;
// The thread keeps under 50 ms queued at 44.1 kHz, which rides out a late wake without adding much delay.
constexpr uint32_t TargetFrames = 2048;
constexpr uint32_t BlockFrames = 256;

int nextId = 0;

}

std::unique_ptr<OpenALWebOutput> OpenALWebOutput::start(ALCdevice *device, int sampleRate)
{
#if !defined(GENONLINE_WEB_BROWSER)
	// A Node build has no page to play the mix, so its audio stays off.
	(void)device;
	(void)sampleRate;
	return nullptr;
#else
	auto renderSamples = reinterpret_cast<LPALCRENDERSAMPLESSOFT>(alcGetProcAddress(device, "alcRenderSamplesSOFT"));
	if (device == nullptr || renderSamples == nullptr || sampleRate <= 0)
	{
		return nullptr;
	}
	// The worklet may still write the read counter while its context closes, so the ring is never freed.
	void *memory = std::calloc(1, sizeof(Ring) + sizeof(float) * RingFrames * 2);
	if (memory == nullptr)
	{
		return nullptr;
	}
	std::unique_ptr<OpenALWebOutput> output(new OpenALWebOutput);
	output->m_device = device;
	output->m_renderSamples = renderSamples;
	output->m_ring = new (memory) Ring;
	output->m_ring->capacityFrames = RingFrames;
	output->m_samples = reinterpret_cast<float *>(static_cast<char *>(memory) + sizeof(Ring));
	output->m_id = ++nextId;
	MAIN_THREAD_ASYNC_EM_ASM(Module.genonlineAudioStart($0, $1, $2), output->m_id, output->m_ring, sampleRate);
	output->m_thread = std::thread([raw = output.get()] { raw->render(); });
	return output;
#endif
}

OpenALWebOutput::~OpenALWebOutput()
{
	m_stop.store(true, std::memory_order_relaxed);
	if (m_thread.joinable())
	{
		m_thread.join();
	}
	MAIN_THREAD_ASYNC_EM_ASM(Module.genonlineAudioStop($0), m_id);
}

void OpenALWebOutput::render()
{
	float block[BlockFrames * 2];
	while (!m_stop.load(std::memory_order_relaxed))
	{
		const uint32_t written = m_ring->written.load(std::memory_order_relaxed);
		const uint32_t queued = written - m_ring->read.load(std::memory_order_acquire);
		if (queued + BlockFrames > TargetFrames)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
			continue;
		}
		m_renderSamples(m_device, block, BlockFrames);
		for (uint32_t frame = 0; frame < BlockFrames; ++frame)
		{
			float *target = &m_samples[((written + frame) & (RingFrames - 1)) * 2];
			target[0] = block[frame * 2];
			target[1] = block[frame * 2 + 1];
		}
		m_ring->written.store(written + BlockFrames, std::memory_order_release);
	}
}

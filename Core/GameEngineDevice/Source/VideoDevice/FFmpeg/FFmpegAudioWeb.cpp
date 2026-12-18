// The web build has no FFmpeg, so it decodes the WAV and MP3 sounds of the game with dr_wav and dr_mp3.

#define DR_WAV_IMPLEMENTATION
#define DR_MP3_IMPLEMENTATION
#include <dr_wav.h>
#include <dr_mp3.h>

#include "VideoDevice/FFmpeg/FFmpegAudioFile.h"
#include "VideoDevice/FFmpeg/FFmpegAudioMetadata.h"
#include "Common/AsciiString.h"
#include "Common/FileSystem.h"
#include "Common/file.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace
{

constexpr Int DecodeFrames = 4096;

constexpr uint32_t SpeakerFrontLeft = 0x1;
constexpr uint32_t SpeakerFrontRight = 0x2;
constexpr uint32_t SpeakerFrontCenter = 0x4;
constexpr uint32_t SpeakerLowFrequency = 0x8;
constexpr uint32_t SpeakerBackLeft = 0x10;
constexpr uint32_t SpeakerBackRight = 0x20;
constexpr uint32_t SpeakerBackCenter = 0x100;
constexpr uint32_t SpeakerSideLeft = 0x200;
constexpr uint32_t SpeakerSideRight = 0x400;
// Front left of center, back left, side left, top front left and top back left.
constexpr uint32_t LeftSpeakers = 0x40 | SpeakerBackLeft | SpeakerSideLeft | 0x1000 | 0x8000;
// Front right of center, back right, side right, top front right and top back right.
constexpr uint32_t RightSpeakers = 0x80 | SpeakerBackRight | SpeakerSideRight | 0x4000 | 0x20000;

// The layout libswresample assumes for a WAVE file without a channel mask.
uint32_t defaultChannelMask(Int channels)
{
	switch (channels)
	{
	case 2: return SpeakerFrontLeft | SpeakerFrontRight;
	case 3: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerFrontCenter;
	case 4: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerBackLeft | SpeakerBackRight;
	case 5: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerFrontCenter | SpeakerBackLeft | SpeakerBackRight;
	case 6: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerFrontCenter | SpeakerLowFrequency | SpeakerBackLeft | SpeakerBackRight;
	case 7: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerFrontCenter | SpeakerLowFrequency | SpeakerBackCenter | SpeakerSideLeft | SpeakerSideRight;
	case 8: return SpeakerFrontLeft | SpeakerFrontRight | SpeakerFrontCenter | SpeakerLowFrequency | SpeakerBackLeft | SpeakerBackRight | SpeakerSideLeft | SpeakerSideRight;
	default: return 0;
	}
}

bool readAll(File *file, std::vector<unsigned char> &bytes)
{
	if (file == nullptr)
	{
		return false;
	}
	const Int size = file->size();
	bool read = size > 0;
	if (read)
	{
		bytes.resize(static_cast<size_t>(size));
		read = file->read(bytes.data(), size) == size;
	}
	file->close();
	return read;
}

bool isWave(const std::vector<unsigned char> &bytes)
{
	return bytes.size() >= 4 && std::memcmp(bytes.data(), "RIFF", 4) == 0;
}

class Source
{
public:
	~Source()
	{
		close();
	}

	bool open(std::vector<unsigned char> bytes)
	{
		close();
		m_bytes = std::move(bytes);
		if (isWave(m_bytes))
		{
			m_isWave = drwav_init_memory(&m_wave, m_bytes.data(), m_bytes.size(), nullptr);
			m_open = m_isWave;
		}
		else
		{
			m_open = drmp3_init_memory(&m_mp3, m_bytes.data(), m_bytes.size(), nullptr);
		}
		if (m_open && (sampleRate() <= 0 || channels() <= 0))
		{
			close();
		}
		return m_open;
	}

	void close()
	{
		if (m_open)
		{
			if (m_isWave)
			{
				drwav_uninit(&m_wave);
			}
			else
			{
				drmp3_uninit(&m_mp3);
			}
		}
		m_open = false;
		m_isWave = false;
		m_bytes.clear();
	}

	bool isOpen() const { return m_open; }
	Int sampleRate() const { return static_cast<Int>(m_isWave ? m_wave.sampleRate : m_mp3.sampleRate); }
	Int channels() const { return static_cast<Int>(m_isWave ? m_wave.channels : m_mp3.channels); }
	uint32_t channelMask() const { return m_isWave ? m_wave.fmt.channelMask : 0; }

	// Reads interleaved float frames with every channel of the file and returns the number of frames read.
	Int read(float *output, Int frames)
	{
		if (!m_open)
		{
			return 0;
		}
		const drwav_uint64 count = static_cast<drwav_uint64>(frames);
		return static_cast<Int>(m_isWave ? drwav_read_pcm_frames_f32(&m_wave, count, output) : drmp3_read_pcm_frames_f32(&m_mp3, count, output));
	}

	Int64 lengthFrames()
	{
		if (!m_open)
		{
			return 0;
		}
		if (m_isWave)
		{
			return static_cast<Int64>(m_wave.totalPCMFrameCount);
		}
		return static_cast<Int64>(drmp3_get_pcm_frame_count(&m_mp3));
	}

private:
	std::vector<unsigned char> m_bytes;
	drwav m_wave;
	drmp3 m_mp3;
	bool m_open = false;
	bool m_isWave = false;
};

struct FilterHistory
{
	double x1 = 0.0;
	double x2 = 0.0;
	double y1 = 0.0;
	double y2 = 0.0;
};

short toShort(float sample)
{
	const float scaled = std::round(std::clamp(sample, -1.0f, 1.0f) * 32767.0f);
	return static_cast<short>(scaled);
}

}

struct FFmpegAudioFile::State
{
	Source source;
	FFmpegPcmCallback callback;
	Int rate = 0;
	Int channels = 0;
	Int sourceRate = 0;
	Int sourceChannels = 0;
	float normalizedCutoff = 1.0f;
	double b0 = 0.0;
	double a1 = 0.0;
	double a2 = 0.0;
	std::vector<FilterHistory> history;
	std::vector<float> decoded;
	std::vector<float> mixed;
	std::vector<short> pcm;
	// The resampler keeps the last input frame so that it interpolates across decode blocks.
	std::vector<float> previous;
	// The resampler phase in input frames times the output rate, so that it advances by exactly the source rate.
	Int64 phase = 0;
	bool primed = false;
	bool finished = false;
	bool failed = false;

	bool filterEnabled() const
	{
		return normalizedCutoff > 0.0f && normalizedCutoff < 0.999f;
	}

	void prepareFilter()
	{
		history.assign(static_cast<size_t>(sourceChannels), FilterHistory{});
		if (!filterEnabled())
		{
			return;
		}
		const double c = 1.0 / std::tan(1.57079632679489661923 * normalizedCutoff);
		const double rootTwo = std::sqrt(2.0);
		b0 = 1.0 / (1.0 + rootTwo * c + c * c);
		// Miles stores feedback coefficients with 12-bit fractional precision.
		a1 = std::round(2.0 * (1.0 - c * c) * b0 * 4096.0) / 4096.0;
		a2 = std::round((1.0 - rootTwo * c + c * c) * b0 * 4096.0) / 4096.0;
	}

	void filter(Int frames)
	{
		if (!filterEnabled())
		{
			return;
		}
		for (Int frame = 0; frame < frames; ++frame)
		{
			for (Int channel = 0; channel < sourceChannels; ++channel)
			{
				FilterHistory &h = history[static_cast<size_t>(channel)];
				float &sample = decoded[static_cast<size_t>(frame) * sourceChannels + channel];
				const double input = sample;
				const double output = b0 * (input + 2.0 * h.x1 + h.x2) - a1 * h.y1 - a2 * h.y2;
				h.x2 = h.x1;
				h.x1 = input;
				h.y2 = h.y1;
				h.y1 = output;
				sample = static_cast<float>(output);
			}
		}
	}

	std::vector<float> leftGain;
	std::vector<float> rightGain;

	// Builds a stereo downmix from the speaker of each channel, scaled so that no output exceeds full scale, as libswresample does.
	void prepareMix(uint32_t mask)
	{
		leftGain.assign(static_cast<size_t>(sourceChannels), 0.0f);
		rightGain.assign(static_cast<size_t>(sourceChannels), 0.0f);
		if (sourceChannels == 1)
		{
			leftGain[0] = 1.0f;
			rightGain[0] = 1.0f;
			return;
		}
		if (mask == 0)
		{
			mask = defaultChannelMask(sourceChannels);
		}
		const float half = 0.70710678f;
		uint32_t remaining = mask;
		for (Int channel = 0; channel < sourceChannels; ++channel)
		{
			// The channels of a WAVE file follow the set bits of its mask from the lowest up.
			const uint32_t speaker = remaining & (~remaining + 1);
			remaining &= ~speaker;
			float &left = leftGain[static_cast<size_t>(channel)];
			float &right = rightGain[static_cast<size_t>(channel)];
			if (speaker == SpeakerFrontLeft)
			{
				left = 1.0f;
			}
			else if (speaker == SpeakerFrontRight)
			{
				right = 1.0f;
			}
			else if (speaker == SpeakerLowFrequency)
			{
			}
			else if ((speaker & LeftSpeakers) != 0)
			{
				left = half;
			}
			else if ((speaker & RightSpeakers) != 0)
			{
				right = half;
			}
			else
			{
				left = half;
				right = half;
			}
		}
		float leftSum = 0.0f;
		float rightSum = 0.0f;
		for (Int channel = 0; channel < sourceChannels; ++channel)
		{
			leftSum += leftGain[static_cast<size_t>(channel)];
			rightSum += rightGain[static_cast<size_t>(channel)];
		}
		const float scale = 1.0f / std::max(1.0f, std::max(leftSum, rightSum));
		for (Int channel = 0; channel < sourceChannels; ++channel)
		{
			leftGain[static_cast<size_t>(channel)] *= scale;
			rightGain[static_cast<size_t>(channel)] *= scale;
		}
	}

	// Maps the channels of the file onto the requested channels, where mono is duplicated as the native decoder does.
	void mix(Int frames)
	{
		mixed.resize(static_cast<size_t>(frames) * channels);
		for (Int frame = 0; frame < frames; ++frame)
		{
			const float *input = &decoded[static_cast<size_t>(frame) * sourceChannels];
			float left = 0.0f;
			float right = 0.0f;
			for (Int channel = 0; channel < sourceChannels; ++channel)
			{
				left += leftGain[static_cast<size_t>(channel)] * input[channel];
				right += rightGain[static_cast<size_t>(channel)] * input[channel];
			}
			float *output = &mixed[static_cast<size_t>(frame) * channels];
			if (channels == 1)
			{
				output[0] = sourceChannels == 1 ? left : 0.5f * (left + right);
			}
			else
			{
				output[0] = left;
				output[1] = right;
			}
		}
	}

	void emit(Int frames)
	{
		if (frames > 0 && callback != nullptr)
		{
			callback(pcm.data(), frames);
		}
	}

	void resample(Int frames)
	{
		if (rate == sourceRate)
		{
			pcm.resize(static_cast<size_t>(frames) * channels);
			for (size_t index = 0; index < pcm.size(); ++index)
			{
				pcm[index] = toShort(mixed[index]);
			}
			emit(frames);
			return;
		}
		const Int64 outputRate = rate;
		pcm.clear();
		Int produced = 0;
		// A phase of 0 is mixed[0], and a negative phase lies between the frame held in previous and mixed[0].
		while (phase < (static_cast<Int64>(frames) - 1) * outputRate)
		{
			const Int base = phase < 0 ? -1 : static_cast<Int>(phase / outputRate);
			const float fraction = static_cast<float>(phase - static_cast<Int64>(base) * outputRate) / static_cast<float>(outputRate);
			for (Int channel = 0; channel < channels; ++channel)
			{
				const float left = base < 0 ? previous[static_cast<size_t>(channel)] : mixed[static_cast<size_t>(base) * channels + channel];
				const float right = mixed[static_cast<size_t>(base + 1) * channels + channel];
				pcm.push_back(toShort(left + (right - left) * fraction));
			}
			++produced;
			phase += sourceRate;
		}
		phase -= static_cast<Int64>(frames) * outputRate;
		previous.assign(mixed.end() - channels, mixed.end());
		primed = true;
		emit(produced);
	}

	// Holds the last frame of the file for the output frames that fall after it.
	void drain()
	{
		if (rate == sourceRate || !primed)
		{
			return;
		}
		pcm.clear();
		Int produced = 0;
		while (phase < 0)
		{
			for (Int channel = 0; channel < channels; ++channel)
			{
				pcm.push_back(toShort(previous[static_cast<size_t>(channel)]));
			}
			++produced;
			phase += sourceRate;
		}
		emit(produced);
	}

	void reset()
	{
		source.close();
		rate = 0;
		channels = 0;
		sourceRate = 0;
		sourceChannels = 0;
		normalizedCutoff = 1.0f;
		history.clear();
		previous.clear();
		phase = 0;
		primed = false;
		finished = false;
		failed = false;
	}
};

FFmpegAudioFile::FFmpegAudioFile()
	: m_state(std::make_unique<State>())
{
}

FFmpegAudioFile::~FFmpegAudioFile()
{
	close();
}

Bool FFmpegAudioFile::open(File *file, Int sampleRate, Int channels, float normalizedCutoff)
{
	close();
	std::vector<unsigned char> bytes;
	if (!readAll(file, bytes) || !m_state->source.open(std::move(bytes)))
	{
		return FALSE;
	}
	State &state = *m_state;
	state.sourceRate = state.source.sampleRate();
	state.sourceChannels = state.source.channels();
	state.rate = sampleRate == 0 ? state.sourceRate : sampleRate;
	state.channels = channels == 0 ? getSourceNumChannels() : channels;
	if (state.rate <= 0 || (state.channels != 1 && state.channels != 2) || !std::isfinite(normalizedCutoff))
	{
		close();
		return FALSE;
	}
	state.normalizedCutoff = normalizedCutoff;
	state.prepareFilter();
	state.prepareMix(state.source.channelMask());
	return TRUE;
}

void FFmpegAudioFile::close()
{
	m_state->reset();
}

void FFmpegAudioFile::setErrorLogging(Bool enabled)
{
	(void)enabled;
}

Bool FFmpegAudioFile::decodePacket()
{
	State &state = *m_state;
	if (state.finished || state.failed || !state.source.isOpen())
	{
		return FALSE;
	}
	state.decoded.resize(static_cast<size_t>(DecodeFrames) * state.sourceChannels);
	const Int frames = state.source.read(state.decoded.data(), DecodeFrames);
	if (frames <= 0)
	{
		state.finished = true;
		state.drain();
		return FALSE;
	}
	state.filter(frames);
	state.mix(frames);
	state.resample(frames);
	return TRUE;
}

Bool FFmpegAudioFile::hasError() const
{
	return m_state->failed;
}

void FFmpegAudioFile::setPcmCallback(FFmpegPcmCallback callback)
{
	m_state->callback = std::move(callback);
}

Int FFmpegAudioFile::getSampleRate() const
{
	return m_state->rate;
}

Int FFmpegAudioFile::getNumChannels() const
{
	return m_state->channels;
}

Int FFmpegAudioFile::getSourceSampleRate() const
{
	return m_state->sourceRate;
}

Int FFmpegAudioFile::getSourceNumChannels() const
{
	return std::min(m_state->sourceChannels, 2);
}

Real FFmpegAudioMetadata::getLengthMS(const AsciiString &filename) const
{
	if (filename.isEmpty() || TheFileSystem == nullptr)
	{
		return 0.0f;
	}
	auto found = m_lengths.find(filename.str());
	if (found != m_lengths.end())
	{
		return found->second;
	}
	std::vector<unsigned char> bytes;
	Source source;
	if (!readAll(TheFileSystem->openFile(filename.str()), bytes) || !source.open(std::move(bytes)))
	{
		return 0.0f;
	}
	const Real result = static_cast<Real>(source.lengthFrames() * 1000 / source.sampleRate());
	if (m_lengths.size() >= 4096)
	{
		m_lengths.clear();
	}
	m_lengths.emplace(filename.str(), result);
	return result;
}

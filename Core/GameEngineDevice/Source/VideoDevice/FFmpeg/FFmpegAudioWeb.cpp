// The web build has no FFmpeg yet, so every sound fails to open and has no length.

#include "VideoDevice/FFmpeg/FFmpegAudioFile.h"
#include "VideoDevice/FFmpeg/FFmpegAudioMetadata.h"
#include "Common/file.h"

struct FFmpegAudioFile::State
{
};

FFmpegAudioFile::FFmpegAudioFile()
	: m_state(std::make_unique<State>())
{
}

FFmpegAudioFile::~FFmpegAudioFile()
{
}

Bool FFmpegAudioFile::open(File *file, Int sampleRate, Int channels, float normalizedCutoff)
{
	if (file != nullptr)
	{
		file->close();
	}
	(void)sampleRate;
	(void)channels;
	(void)normalizedCutoff;
	return FALSE;
}

void FFmpegAudioFile::close()
{
}

void FFmpegAudioFile::setErrorLogging(Bool enabled)
{
	(void)enabled;
}

Bool FFmpegAudioFile::decodePacket()
{
	return FALSE;
}

Bool FFmpegAudioFile::hasError() const
{
	return TRUE;
}

void FFmpegAudioFile::setPcmCallback(FFmpegPcmCallback callback)
{
	(void)callback;
}

Int FFmpegAudioFile::getSampleRate() const
{
	return 0;
}

Int FFmpegAudioFile::getNumChannels() const
{
	return 0;
}

Int FFmpegAudioFile::getSourceSampleRate() const
{
	return 0;
}

Int FFmpegAudioFile::getSourceNumChannels() const
{
	return 0;
}

Real FFmpegAudioMetadata::getLengthMS(const AsciiString &filename) const
{
	(void)filename;
	return 0.0f;
}

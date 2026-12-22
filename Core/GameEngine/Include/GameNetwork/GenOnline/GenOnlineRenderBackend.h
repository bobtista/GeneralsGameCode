#pragma once
#include <string>

// The values of render.backend in settings.client.json. Every exe knows every value, and each exe runs only the backends it has.
enum class GenOnlineRenderBackend
{
	D3D9Ex,
	D3D8,
	Bgfx,
};

namespace GenOnlineRenderBackends
{
	constexpr GenOnlineRenderBackend Default = GenOnlineRenderBackend::D3D9Ex;

	inline const char* Name(GenOnlineRenderBackend backend)
	{
		switch (backend)
		{
		case GenOnlineRenderBackend::D3D8:
			return "d3d8";
		case GenOnlineRenderBackend::Bgfx:
			return "bgfx";
		case GenOnlineRenderBackend::D3D9Ex:
		default:
			return "d3d9ex";
		}
	}

	// Returns false for a name no exe knows and leaves backend unchanged.
	inline bool FromName(const std::string& name, GenOnlineRenderBackend& backend)
	{
		for (GenOnlineRenderBackend known : { GenOnlineRenderBackend::D3D9Ex, GenOnlineRenderBackend::D3D8, GenOnlineRenderBackend::Bgfx })
		{
			if (name == Name(known))
			{
				backend = known;
				return true;
			}
		}
		return false;
	}

	// Whether this exe has the backend compiled in.
	inline bool Available(GenOnlineRenderBackend backend)
	{
#if defined(GGC_RENDER_BACKEND_BGFX)
		return backend == GenOnlineRenderBackend::Bgfx;
#else
		return backend == GenOnlineRenderBackend::D3D9Ex || backend == GenOnlineRenderBackend::D3D8;
#endif
	}

	// The backend this exe runs for a stored value, which is the stored one when the exe has it.
	inline GenOnlineRenderBackend Running(GenOnlineRenderBackend stored)
	{
		if (Available(stored))
		{
			return stored;
		}
#if defined(GGC_RENDER_BACKEND_BGFX)
		return GenOnlineRenderBackend::Bgfx;
#else
		return GenOnlineRenderBackend::D3D9Ex;
#endif
	}
}

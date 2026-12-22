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

	// A build with the D3D8 runtime runs D3D8 and the D3D9Ex translation layer over it.
#if defined(GGC_HAS_D3D8)
	constexpr bool HasD3D8 = true;
#else
	constexpr bool HasD3D8 = false;
#endif
#if defined(GGC_RENDER_BACKEND_BGFX)
	constexpr bool HasBgfx = true;
#else
	constexpr bool HasBgfx = false;
#endif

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
		switch (backend)
		{
		case GenOnlineRenderBackend::D3D9Ex:
		case GenOnlineRenderBackend::D3D8:
			return HasD3D8;
		case GenOnlineRenderBackend::Bgfx:
			return HasBgfx;
		}
		return false;
	}

	// The backend this exe runs for a stored value, which is the stored one when the exe has it.
	inline GenOnlineRenderBackend Running(GenOnlineRenderBackend stored)
	{
		if (Available(stored))
		{
			return stored;
		}
		return Available(Default) ? Default : GenOnlineRenderBackend::Bgfx;
	}
}

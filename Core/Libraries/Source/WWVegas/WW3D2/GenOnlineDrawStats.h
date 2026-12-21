#pragma once

// Tags the draws of an engine pass with a category for the bgfx draw stats in the frame timing CSV.
// The tag compiles to nothing outside builds that hold the bgfx backend and GGC_DIAGNOSTIC_TOOLS.
#if defined(GGC_HAS_BGFX) && defined(GGC_DIAGNOSTIC_TOOLS)

namespace GenOnlineDrawStats
{
	enum Context
	{
		Context_None,
		Context_Terrain,
		Context_Water,
		Context_Decals,
		Context_Units
	};

	// Returns the previous context.
	Context Swap_Context(Context context);

	class ContextScope
	{
	public:
		explicit ContextScope(Context context) : m_previous(Swap_Context(context)) {}
		~ContextScope() { Swap_Context(m_previous); }

	private:
		ContextScope(const ContextScope &);
		ContextScope &operator=(const ContextScope &);

		Context m_previous;
	};
}

#define GENONLINE_DRAW_STATS_CONTEXT(context) \
	GenOnlineDrawStats::ContextScope genOnlineDrawStatsContext(GenOnlineDrawStats::context)

#else

#define GENONLINE_DRAW_STATS_CONTEXT(context) static_cast<void>(0)

#endif

#include <gtest/gtest.h>

#include "GameNetwork/GenOnline/GenOnlineRenderBackend.h"

using namespace GenOnlineRenderBackends;

TEST(GenOnlineRenderBackendValue, EveryBackendNameRoundTrips)
{
	for (GenOnlineRenderBackend backend : { GenOnlineRenderBackend::D3D9Ex, GenOnlineRenderBackend::D3D8, GenOnlineRenderBackend::Bgfx })
	{
		GenOnlineRenderBackend read = GenOnlineRenderBackend::D3D9Ex;
		EXPECT_TRUE(FromName(Name(backend), read));
		EXPECT_EQ(read, backend);
	}
	EXPECT_STREQ(Name(GenOnlineRenderBackend::Bgfx), "bgfx");
}

TEST(GenOnlineRenderBackendValue, UnknownNameIsRejected)
{
	GenOnlineRenderBackend read = GenOnlineRenderBackend::D3D8;
	EXPECT_FALSE(FromName("vulkan", read));
	EXPECT_FALSE(FromName("D3D9EX", read));
	EXPECT_FALSE(FromName("", read));
	EXPECT_EQ(read, GenOnlineRenderBackend::D3D8);
}

TEST(GenOnlineRenderBackendValue, BuildRunsItsOwnBackendForOneItLacks)
{
#if defined(GGC_HAS_BGFX) && defined(GGC_HAS_D3D8)
	for (GenOnlineRenderBackend backend : { GenOnlineRenderBackend::D3D9Ex, GenOnlineRenderBackend::D3D8, GenOnlineRenderBackend::Bgfx })
	{
		EXPECT_TRUE(Available(backend));
		EXPECT_EQ(Running(backend), backend);
	}
#elif defined(GGC_HAS_BGFX)
	EXPECT_TRUE(Available(GenOnlineRenderBackend::Bgfx));
	EXPECT_FALSE(Available(GenOnlineRenderBackend::D3D9Ex));
	EXPECT_FALSE(Available(GenOnlineRenderBackend::D3D8));
	EXPECT_EQ(Running(GenOnlineRenderBackend::D3D9Ex), GenOnlineRenderBackend::Bgfx);
	EXPECT_EQ(Running(GenOnlineRenderBackend::D3D8), GenOnlineRenderBackend::Bgfx);
	EXPECT_EQ(Running(GenOnlineRenderBackend::Bgfx), GenOnlineRenderBackend::Bgfx);
#else
	EXPECT_TRUE(Available(GenOnlineRenderBackend::D3D9Ex));
	EXPECT_TRUE(Available(GenOnlineRenderBackend::D3D8));
	EXPECT_FALSE(Available(GenOnlineRenderBackend::Bgfx));
	EXPECT_EQ(Running(GenOnlineRenderBackend::Bgfx), GenOnlineRenderBackend::D3D9Ex);
	EXPECT_EQ(Running(GenOnlineRenderBackend::D3D8), GenOnlineRenderBackend::D3D8);
	EXPECT_EQ(Running(GenOnlineRenderBackend::D3D9Ex), GenOnlineRenderBackend::D3D9Ex);
#endif
}

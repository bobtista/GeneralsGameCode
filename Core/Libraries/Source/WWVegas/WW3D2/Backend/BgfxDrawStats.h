#pragma once

#include <bgfx/bgfx.h>

#include <cstdint>

// GGC_DIAGNOSTIC_TOOLS builds route the bgfx calls of the backend through bgfxc so the frame timing CSV can count
// submits, state, program and texture changes, uniforms and uploads per draw category.
#if defined(GGC_DIAGNOSTIC_TOOLS)

namespace BgfxDrawStats
{
    extern bool g_active;

    void Count_Submit(bgfx::ViewId view, bgfx::ProgramHandle program, uint8_t flags);
    void Count_Discard(uint8_t flags);
    void Count_State(uint64_t state);
    void Count_Texture(uint8_t stage, bgfx::TextureHandle handle, uint32_t flags);
    void Count_Uniform();
    void Count_Upload(uint32_t bytes);
}

namespace bgfxc
{
    inline void submit(bgfx::ViewId id, bgfx::ProgramHandle program, uint32_t depth = 0, uint8_t flags = BGFX_DISCARD_ALL)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Submit(id, program, flags);
        }
        bgfx::submit(id, program, depth, flags);
    }

    inline void discard(uint8_t flags = BGFX_DISCARD_ALL)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Discard(flags);
        }
        bgfx::discard(flags);
    }

    inline void setState(uint64_t state, uint32_t rgba = 0)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_State(state);
        }
        bgfx::setState(state, rgba);
    }

    inline void setTexture(uint8_t stage, bgfx::UniformHandle sampler, bgfx::TextureHandle handle, uint32_t flags = UINT32_MAX)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Texture(stage, handle, flags);
        }
        bgfx::setTexture(stage, sampler, handle, flags);
    }

    inline void setUniform(bgfx::UniformHandle handle, const void * value, uint16_t num = 1)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Uniform();
        }
        bgfx::setUniform(handle, value, num);
    }

    inline const bgfx::Memory * alloc(uint32_t size)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Upload(size);
        }
        return bgfx::alloc(size);
    }

    inline const bgfx::Memory * copy(const void * data, uint32_t size)
    {
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Upload(size);
        }
        return bgfx::copy(data, size);
    }

    inline void allocTransientVertexBuffer(bgfx::TransientVertexBuffer * tvb, uint32_t num, const bgfx::VertexLayout & layout)
    {
        bgfx::allocTransientVertexBuffer(tvb, num, layout);
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Upload(tvb->size);
        }
    }

    inline void allocTransientIndexBuffer(bgfx::TransientIndexBuffer * tib, uint32_t num, bool index32 = false)
    {
        bgfx::allocTransientIndexBuffer(tib, num, index32);
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Upload(tib->size);
        }
    }

    inline bool allocTransientBuffers(bgfx::TransientVertexBuffer * tvb, const bgfx::VertexLayout & layout, uint32_t numVertices,
        bgfx::TransientIndexBuffer * tib, uint32_t numIndices, bool index32 = false)
    {
        const bool allocated = bgfx::allocTransientBuffers(tvb, layout, numVertices, tib, numIndices, index32);
        if (BgfxDrawStats::g_active && allocated)
        {
            BgfxDrawStats::Count_Upload(tvb->size + tib->size);
        }
        return allocated;
    }

    inline void allocInstanceDataBuffer(bgfx::InstanceDataBuffer * idb, uint32_t num, uint16_t stride)
    {
        bgfx::allocInstanceDataBuffer(idb, num, stride);
        if (BgfxDrawStats::g_active)
        {
            BgfxDrawStats::Count_Upload(idb->size);
        }
    }
}

#else

namespace bgfxc = bgfx;

#endif

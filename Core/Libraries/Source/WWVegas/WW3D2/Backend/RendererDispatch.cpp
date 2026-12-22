/*
**	Command & Conquer Generals Zero Hour(tm)
**	Copyright 2026 TheSuperHackers
**
**	This program is free software: you can redistribute it and/or modify
**	it under the terms of the GNU General Public License as published by
**	the Free Software Foundation, either version 3 of the License, or
**	(at your option) any later version.
**
**	This program is distributed in the hope that it will be useful,
**	but WITHOUT ANY WARRANTY; without even the implied warranty of
**	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
**	GNU General Public License for more details.
**
**	You should have received a copy of the GNU General Public License
**	along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "WW3D2/RenderBackend.h"

#if defined(GGC_RENDER_MULTI_BACKEND)

#include "WW3D2/dx8wrapper.h"

// The D3D8 backend runs until startup picks one, so tools, headless runs and calls before the pick reach a backend.
static DX8RenderBackend DX8Instance;
static BgfxRenderBackend BgfxInstance;
static RenderBackend * ActiveBackend = &DX8Instance;

RenderBackend * Renderer_DX8_Backend()
{
    return &DX8Instance;
}

RenderBackend * Renderer_Bgfx_Backend()
{
    return &BgfxInstance;
}

RenderBackend * Renderer_Active_Backend()
{
    return ActiveBackend;
}

void Renderer_Select_Backend(RenderBackend * backend)
{
#if defined(GENONLINE)
    // The D3D9Ex layer starts on and borderless, and DX8Wrapper places the window by it, while the bgfx build sees it off.
    if (backend == &BgfxInstance)
    {
        DX8Wrapper::Set_GenOnline_Render_Backend(false, false);
    }
#endif
    ActiveBackend = backend;
}

#define GGC_RENDERER_METHOD(return_type, name, parameters, arguments) \
    return_type Renderer::name parameters \
    { \
        return Renderer_Active_Backend()->name arguments; \
    }
#include "WW3D2/RendererMethods.inl"
#undef GGC_RENDERER_METHOD

#endif

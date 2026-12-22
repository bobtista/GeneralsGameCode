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

// A build with several backends defines the Renderer methods in one class per backend, and RendererDispatch.cpp
// forwards each Renderer call to the selected backend.

#pragma once

#include "WW3D2/Renderer.h"

#if defined(GGC_RENDER_MULTI_BACKEND)

class RenderBackend
{
public:
    typedef Renderer::ScreenShotPixelsCallback ScreenShotPixelsCallback;

    virtual ~RenderBackend() {}

#define GGC_RENDERER_METHOD(return_type, name, parameters, arguments) virtual return_type name parameters = 0;
#include "WW3D2/RendererMethods.inl"
#undef GGC_RENDERER_METHOD
};

class DX8RenderBackend final : public RenderBackend
{
public:
#define GGC_RENDERER_METHOD(return_type, name, parameters, arguments) return_type name parameters override;
#include "WW3D2/RendererMethods.inl"
#undef GGC_RENDERER_METHOD
};

class BgfxRenderBackend final : public RenderBackend
{
public:
#define GGC_RENDERER_METHOD(return_type, name, parameters, arguments) return_type name parameters override;
#include "WW3D2/RendererMethods.inl"
#undef GGC_RENDERER_METHOD
};

RenderBackend * Renderer_Active_Backend();
void Renderer_Select_Backend(RenderBackend * backend);
RenderBackend * Renderer_DX8_Backend();
RenderBackend * Renderer_Bgfx_Backend();
// Whether the bgfx renderer of this build can create its device, checked before the bgfx backend is picked.
bool Renderer_Bgfx_Preflight();

#define DX8_RENDERER DX8RenderBackend
#define BGFX_RENDERER BgfxRenderBackend

#else

#define DX8_RENDERER Renderer
#define BGFX_RENDERER Renderer

#endif

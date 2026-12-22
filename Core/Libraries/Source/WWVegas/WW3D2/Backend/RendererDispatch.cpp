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

bool Renderer_Bgfx_Preflight()
{
#if defined(_WIN32) && defined(GGC_BGFX_RENDERER_DX11)
    // bgfx loads Direct3D 11 at runtime as well, so the check links no Direct3D 11 library and keeps the module loaded.
    HMODULE module = ::LoadLibraryA("d3d11.dll");
    if (module == nullptr)
    {
        return false;
    }
    typedef HRESULT (WINAPI * CreateDeviceFunction)(void * adapter, int driver_type, HMODULE software, UINT flags, const int * feature_levels, UINT feature_level_count, UINT sdk_version, IUnknown ** device, int * feature_level, IUnknown ** context);
    CreateDeviceFunction create_device = reinterpret_cast<CreateDeviceFunction>(::GetProcAddress(module, "D3D11CreateDevice"));
    if (create_device == nullptr)
    {
        return false;
    }
    // The bgfx shaders are shader model 5, which needs a hardware device of feature level 11_0.
    const int feature_level_11_0 = 0xb000;
    const int driver_type_hardware = 1;
    const UINT sdk_version = 7;
    IUnknown * device = nullptr;
    IUnknown * context = nullptr;
    const HRESULT result = create_device(nullptr, driver_type_hardware, nullptr, 0, &feature_level_11_0, 1, sdk_version, &device, nullptr, &context);
    if (context != nullptr)
    {
        context->Release();
    }
    if (device != nullptr)
    {
        device->Release();
    }
    return SUCCEEDED(result) && device != nullptr;
#else
    return true;
#endif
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

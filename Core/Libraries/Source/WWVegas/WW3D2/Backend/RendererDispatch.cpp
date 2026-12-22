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

static RenderBackend * ActiveBackend = nullptr;

RenderBackend * Renderer_Active_Backend()
{
    return ActiveBackend;
}

void Renderer_Select_Backend(RenderBackend * backend)
{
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

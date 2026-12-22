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

#pragma once

#include "WW3D2/surfaceclass.h"
#include "WW3D2/texture.h"

#include <vector>

bool BgfxIsBlockCompressedFormat(WW3DFormat format);
bool BgfxBuildTextureMipsFromImage(const SurfaceClass::SurfaceImageData & surface_image, MipCountType mip_level_count,
                                   std::vector<TextureBaseClass::TextureMipSnapshot> & mips);
bool BgfxBuildBlankTextureMips(unsigned width, unsigned height, WW3DFormat format, MipCountType mip_level_count,
                               std::vector<TextureBaseClass::TextureMipSnapshot> & mips);
void BgfxBuildMissingTextureMips(std::vector<TextureBaseClass::TextureMipSnapshot> & mips);

struct RenderTextureStaging
{
    std::vector<TextureBaseClass::TextureMipSnapshot> Mips;
};

bool BgfxGetTextureStagingLayout(WW3DFormat format, unsigned int width, unsigned int height, unsigned int & pitch, unsigned int & rows);
bool BgfxIsTextureStagingFormat(WW3DFormat format);
unsigned int BgfxGetTextureStagingLevelCount(unsigned int width, unsigned int height, unsigned int requested);
bool BgfxBuildTextureThumbnail(const StringClass & filename, const Vector3 & hsv_shift,
                               std::vector<TextureBaseClass::TextureMipSnapshot> & mips);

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

struct BgfxTextureMip
{
    unsigned Width;
    unsigned Height;
    unsigned Pitch;
    WW3DFormat Format;
    std::vector<unsigned char> Data;
};

struct BgfxTextureAtlasRegion
{
    unsigned X;
    unsigned Y;
    unsigned Width;
    unsigned Height;
};

const std::vector<BgfxTextureMip> & BgfxGetTextureMips(const TextureBaseClass * texture);
std::vector<BgfxTextureMip> & BgfxGetMutableTextureMips(TextureBaseClass * texture);
void BgfxSetTextureMips(TextureBaseClass * texture, std::vector<BgfxTextureMip> && mips);
void BgfxUpdateTextureMip(TextureBaseClass * texture, unsigned int level, BgfxTextureMip && mip);
void BgfxMarkTextureMipsChanged(TextureBaseClass * texture);
void BgfxReleaseTextureMips(TextureBaseClass * texture);
unsigned BgfxGetTextureRevision(const TextureBaseClass * texture);
bool BgfxIsTextureMissing(const TextureBaseClass * texture);
void BgfxSetTextureMissing(TextureBaseClass * texture, bool missing);
unsigned BgfxGetTextureNameFlags(const TextureBaseClass * texture);
void BgfxSetTextureNameFlags(TextureBaseClass * texture, unsigned flags);
void BgfxResetTextureNameFlags(TextureBaseClass * texture);
const std::vector<BgfxTextureAtlasRegion> & BgfxGetTextureAtlasRegions(const TextureBaseClass * texture);
void BgfxEraseTextureData(RenderResource resource);
RenderResource BgfxRegisterTextureData(TextureBaseClass * texture);

bool BgfxIsBlockCompressedFormat(WW3DFormat format);
bool BgfxBuildTextureMipsFromImage(const SurfaceClass::SurfaceImageData & surface_image, MipCountType mip_level_count,
                                   std::vector<BgfxTextureMip> & mips);
bool BgfxBuildBlankTextureMips(unsigned width, unsigned height, WW3DFormat format, MipCountType mip_level_count,
                               std::vector<BgfxTextureMip> & mips);
void BgfxBuildMissingTextureMips(std::vector<BgfxTextureMip> & mips);

struct RenderTextureStaging
{
    std::vector<BgfxTextureMip> Mips;
};

bool BgfxGetTextureStagingLayout(WW3DFormat format, unsigned int width, unsigned int height, unsigned int & pitch, unsigned int & rows);
bool BgfxIsTextureStagingFormat(WW3DFormat format);
unsigned int BgfxGetTextureStagingLevelCount(unsigned int width, unsigned int height, unsigned int requested);
bool BgfxBuildTextureThumbnail(const StringClass & filename, const Vector3 & hsv_shift,
                               std::vector<BgfxTextureMip> & mips);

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

#include <cstdint>
#include <vector>

#include "ww3dformat.h"

// -----------------------------------------------------------------------------
// Forward declarations
// -----------------------------------------------------------------------------

class ShaderClass;
class VertexMaterialClass;
class TextureBaseClass;
class TextureClass;
class ZTextureClass;
class SurfaceClass;
class VertexBufferClass;
class IndexBufferClass;
class DynamicVBAccessClass;
class DynamicIBAccessClass;
class LightClass;
class LightEnvironmentClass;
class Matrix4x4;
class Matrix3D;
class Vector3;
class DX8_CleanupHook;
class RenderDeviceDescClass;
struct RenderStateStruct;

// -----------------------------------------------------------------------------
// POD types used by the renderer
// -----------------------------------------------------------------------------

// A single light captured for a sorted batch. Direction follows the legacy
// convention: from the light toward the surface.
struct RenderLight
{
    unsigned int type;
    float position[3];
    float direction[3];
    float diffuse[4];
    float ambient[4];
    float specular[4];
    float range;
    float falloff;
    float attenuation[3];
    float theta;
    float phi;
};

struct RenderImage
{
    unsigned Width = 0;
    unsigned Height = 0;
    WW3DFormat Format = WW3D_FORMAT_UNKNOWN;
    unsigned Pitch = 0;
    std::vector<std::uint8_t> Bytes;

    bool Is_Valid() const
    {
        return Width != 0 && Height != 0 && Pitch != 0 && !Bytes.empty();
    }
};

static const unsigned MAX_TEXTURE_STAGES = 8;
static const unsigned RB_MAX_LIGHTS = 4;

enum RenderTextureFilterCapability
{
    RenderTextureFilterCapability_MinLinear,
    RenderTextureFilterCapability_MagLinear,
    RenderTextureFilterCapability_MipLinear,
    RenderTextureFilterCapability_MinAnisotropic,
    RenderTextureFilterCapability_MagAnisotropic
};

enum RenderTextureAddress
{
    RenderTextureAddress_Wrap,
    RenderTextureAddress_Clamp,
    RenderTextureAddress_Border
};

enum RenderTextureFilter
{
    RenderTextureFilter_None,
    RenderTextureFilter_Point,
    RenderTextureFilter_Linear,
    RenderTextureFilter_Anisotropic
};

enum RenderTextureOpCapability
{
    RenderTextureOpCapability_Disable,
    RenderTextureOpCapability_SelectArg1,
    RenderTextureOpCapability_SelectArg2,
    RenderTextureOpCapability_Modulate,
    RenderTextureOpCapability_Modulate2X,
    RenderTextureOpCapability_Add,
    RenderTextureOpCapability_AddSigned,
    RenderTextureOpCapability_AddSigned2X,
    RenderTextureOpCapability_Subtract,
    RenderTextureOpCapability_AddSmooth,
    RenderTextureOpCapability_BlendTextureAlpha,
    RenderTextureOpCapability_BlendCurrentAlpha,
    RenderTextureOpCapability_ModulateAlphaAddColor,
    RenderTextureOpCapability_BumpEnvMap,
    RenderTextureOpCapability_BumpEnvMapLuminance
};

enum RenderTextureOp
{
    RenderTextureOp_Disable,
    RenderTextureOp_SelectArg1,
    RenderTextureOp_SelectArg2,
    RenderTextureOp_Modulate,
    RenderTextureOp_Modulate2X,
    RenderTextureOp_Add,
    RenderTextureOp_AddSigned,
    RenderTextureOp_AddSigned2X,
    RenderTextureOp_Subtract,
    RenderTextureOp_AddSmooth,
    RenderTextureOp_BlendTextureAlpha,
    RenderTextureOp_BlendCurrentAlpha,
    RenderTextureOp_ModulateAlphaAddColor,
    RenderTextureOp_BumpEnvMap,
    RenderTextureOp_BumpEnvMapLuminance,
    RenderTextureOp_DotProduct3,
    RenderTextureOp_MultiplyAdd
};

enum RenderTextureArg
{
    RenderTextureArg_Diffuse,
    RenderTextureArg_Current,
    RenderTextureArg_Texture,
    RenderTextureArg_TextureFactor,
    RenderTextureArg_Complement = 1 << 4,
    RenderTextureArg_AlphaReplicate = 1 << 5
};

inline RenderTextureArg operator|(RenderTextureArg lhs, RenderTextureArg rhs)
{
    return static_cast<RenderTextureArg>(static_cast<unsigned>(lhs) | static_cast<unsigned>(rhs));
}

struct RenderLightState
{
    RenderLight lights[RB_MAX_LIGHTS];
    bool enabled[RB_MAX_LIGHTS];
};

struct RenderMaterialState
{
    float diffuse[4];
    float ambient[4];
    float specular[4];
    float emissive[4];
    float power;
};

struct RenderDeviceIdentity
{
    unsigned int vendor_id;
    unsigned int device_id;
    std::uint64_t driver_version;
    int max_simultaneous_textures;
    int pixel_shader_major;
    int pixel_shader_minor;
};

struct RenderSortedBatchState
{
    const ShaderClass * shader;
    const VertexMaterialClass * material;
    TextureBaseClass * textures[MAX_TEXTURE_STAGES];
    const Matrix4x4 * world;
    const Matrix4x4 * view;
    RenderLightState lights;
};

enum RenderMaterialColorSource
{
    RenderMaterialColorSource_Material,
    RenderMaterialColorSource_Color1,
    RenderMaterialColorSource_Color2
};

enum RenderViewCapture
{
    RenderViewCapture_Tactical
};

struct RenderScreenVertex
{
    float x;
    float y;
    float z;
    float w;
    unsigned int diffuse;
    float u0;
    float v0;
    float u1;
    float v1;
};

enum RenderShade
{
    RenderShade_Flat,
    RenderShade_Gouraud,
    RenderShade_Phong
};

// Values match legacy cull ordinals so DX8Backend can cast directly.
enum RenderCull
{
    RenderCull_None = 1,
    RenderCull_CW = 2,
    RenderCull_CCW = 3
};

enum RenderDeviceStatus
{
    RenderDeviceStatus_Ok,
    RenderDeviceStatus_Lost,
    RenderDeviceStatus_NotReset
};

enum RenderMSAAMode
{
    RenderMSAAMode_None,
    RenderMSAAMode_2X,
    RenderMSAAMode_4X,
    RenderMSAAMode_8X
};

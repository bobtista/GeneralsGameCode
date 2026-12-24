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

// Translates the fixed function input of the renderer interface into renderer interface enums and the float
// blocks of the uber shader without any graphics API, so every backend that runs the uber shader can share it.

#pragma once

#include "Backend/BgfxBackendTypes.h"
#include "WW3D2/shader.h"

class LightClass;
class LightEnvironmentClass;
class VertexMaterialClass;

// TheSuperHackers @performance bobtista 15/06/2026 Slot layout for the packed
// per-draw material array uniform (u_material). MUST stay in lockstep with the
// #define block in fs_uber.sc / vs_uber.sc / vs_uber_instanced.sc.
enum MaterialUniformSlot
{
    MU_MatDiffuse = 0,
    MU_MatAmbient,
    MU_MatEmissive,
    MU_TssOps0,
    MU_TssOps1,
    MU_AtestParams,
    MU_TexcoordSource,
    MU_VertexColorFlags,
    MU_TexcoordSelect2,
    MU_ProjectedDecalMode,
    MU_GrayscaleEnable,
    MU_ObjectShroudDim,
    MU_CloudParams,
    MU_TexTransform0,
    MU_TexTransform1,
    MU_TexTransform0Z,
    MU_Tex1Transform0,
    MU_Tex1Transform1,
    MU_Tex1TransformZ,
    MU_Tex2Transform0,
    MU_Tex2Transform1,
    MU_TexProjected,
    MU_LegacyPixelShaderMode,
    MU_ZBias,
    MU_LightMapParams,
    MU_TextureFactor,
    MU_COUNT
};

// TSS operation IDs matching fs_uber.sc #defines. Used in BuildTssOpsForShader
// and UpdateTextureStageOps to encode fixed-function texture stage state as
// float uniforms consumed by the uber fragment shader.
static const float kTssDisable       =  0.0f;
static const float kTssSelectArg1    =  1.0f;
static const float kTssSelectArg2    =  2.0f;
static const float kTssModulate      =  3.0f;
static const float kTssModulate2x    =  4.0f;
static const float kTssAdd           =  5.0f;
static const float kTssAddSigned     =  6.0f;
static const float kTssSubtract      =  7.0f;
static const float kTssBlendTexAlpha =  8.0f;
static const float kTssBlendCurAlpha =  9.0f;
static const float kTssAddSmooth     = 10.0f;
static const float kTssAddSigned2x   = 11.0f;
static const float kTssModAlphaAddColor = 12.0f;
static const float kTssModulate4x    = 14.0f;
static const float kTssBlendDiffuseAlpha = 15.0f;
static const float kTssBlendFactorAlpha = 16.0f;
static const float kTssBlendTexAlphaPm = 17.0f;
static const float kTssModColorAddAlpha = 18.0f;
static const float kTssModInvAlphaAddColor = 19.0f;
static const float kTssModInvColorAddAlpha = 20.0f;
static const float kTssDotProduct3   = 21.0f;
static const float kTssMultiplyAdd   = 22.0f;
static const float kTssLerp          = 23.0f;

// Legacy texture operations that RenderBackendTextureOperation does not name.
constexpr unsigned kLegacyTextureOpModulate4x = 6, kLegacyTextureOpBlendDiffuseAlpha = 12, kLegacyTextureOpBlendFactorAlpha = 14;
constexpr unsigned kLegacyTextureOpBlendTextureAlphaPm = 15, kLegacyTextureOpModulateColorAddAlpha = 19;
constexpr unsigned kLegacyTextureOpModulateInvAlphaAddColor = 20, kLegacyTextureOpModulateInvColorAddAlpha = 21, kLegacyTextureOpLerp = 26;
constexpr unsigned kLegacyTextureStageResultArg = 28;

// Shader argument codes, packed per channel as arg1 + 32 * arg2 + 1024 * arg0 into u_tssOps1.
// They must match the SRC_ defines in fs_uber.sc.
constexpr unsigned kTssArgCodeTexture = 0, kTssArgCodeDiffuse = 1, kTssArgCodeCurrent = 2, kTssArgCodeFactor = 3, kTssArgCodeZero = 4;
constexpr unsigned kTssArgCodeComplement = 8, kTssArgCodeAlphaReplicate = 16;
static const unsigned kTextureArgumentSelectMask = 0x0000000f;

constexpr unsigned kTextureAddressWrap = 1, kTextureAddressClamp = 3, kTextureAddressBorder = 4;
constexpr unsigned kTextureSampleNone = 0, kTextureSamplePoint = 1, kTextureSampleLinear = 2, kTextureSampleAnisotropic = 3;
constexpr unsigned kTexcoordGenPassthru = 0x00000000, kTexcoordGenCameraNormal = 0x00010000, kTexcoordGenCameraReflection = 0x00030000, kTexcoordGenCameraPosition = 0x00020000;
constexpr unsigned kTextureTransformDisable = 0, kTextureTransformProjected = 256, kTextureTransformCount2 = 2, kTextureTransformCount3 = 3;
constexpr unsigned kTextureTransformStage0 = 16, kTransformView = 2;
constexpr unsigned kTextureArgCurrent = static_cast<unsigned>(RB_TEXARG_CURRENT), kTextureArgTexture = static_cast<unsigned>(RB_TEXARG_TEXTURE), kTextureArgDiffuse = static_cast<unsigned>(RB_TEXARG_DIFFUSE);
constexpr unsigned kTextureOpDisable = static_cast<unsigned>(RB_TEXOP_DISABLE), kTextureOpSelectArg1 = static_cast<unsigned>(RB_TEXOP_SELECTARG1), kTextureOpSelectArg2 = static_cast<unsigned>(RB_TEXOP_SELECTARG2);

// Default legacy alpha-test reference (0x60/255 = 0.376) used when a shader has ALPHATEST enabled without an explicit reference. Matches the implicit behavior preserved by ShaderClass presets.
const float kDefaultAlphaTestRef = 0x60 / 255.0f;

enum TssUnsupportedKind
{
    TSS_UNSUPPORTED_OPERATION,
    TSS_UNSUPPORTED_ARGUMENT,
    TSS_UNSUPPORTED_RESULT,
    TSS_UNSUPPORTED_STAGE
};

// The pipeline state a ShaderClass selects, in renderer interface enums.
struct FixedFunctionShaderState
{
    BlendFactor srcBlend;
    BlendFactor dstBlend;
    bool alphaBlendEnabled;
    bool colorWriteEnabled;
    CullMode cullMode;
    bool depthTestEnabled;
    bool depthWriteEnabled;
    CompareFunc depthFunc;
};

BlendFactor MapShaderSrcBlendToBackendBlend(ShaderClass::SrcBlendFuncType src);
BlendFactor MapShaderDstBlendToBackendBlend(ShaderClass::DstBlendFuncType dst);
CompareFunc MapShaderDepthCompareToBackendCompare(ShaderClass::DepthCompareType cmp);
FixedFunctionShaderState ResolveShaderState(const ShaderClass & shader);

// Writes the uber shader op IDs of stages 0 and 1 to ops0 (color 0, alpha 0, color 1, alpha 1), their legacy
// arguments to args[stage][channel][index] and the shader alpha test to atestRef and atestFunc.
void BuildTssOpsForShader(const ShaderClass & shader,
                          float * ops0, unsigned (*args)[2][3], float * atestRef, float * atestFunc);

void ReportUnsupportedTextureStageState(TssUnsupportedKind kind, unsigned stage, unsigned state, unsigned value);
float TextureOpToTssOp(unsigned stage, unsigned state, unsigned value);
unsigned TextureArgToTssArgCode(unsigned stage, unsigned state, unsigned value);
bool TssOpUsesArg(float op, unsigned argIndex);

// Packs the legacy arguments that the stage 0 and 1 operations read into the u_tssOps1 codes. stage2Unemulated
// is true when no other uber shader path stands in for an enabled stage 2.
void PackTextureStageArgs(const float (&ops0)[4], const unsigned (&args)[2][2][3], const unsigned (&resultArg)[2],
                          unsigned stage2ColorOp, bool stage2Unemulated, float (&ops1)[4]);

unsigned TextureAddressModeToLegacyStageState(RenderBackendTextureAddressMode mode);
unsigned TextureSampleFilterToLegacyStageState(RenderBackendTextureSampleFilter filter);

float GetTexcoordSource(unsigned texcoordGen);
void SetIdentityTextureTransform(float * row0, float * row1);
void ReadTextureTransform(unsigned stage, float * row0, float * row1);
void ReadTextureTransformZ(unsigned stage, float * rowZ);

// Fills the material constants from a vertex material, or the defaults when material is null.
// vertexColorFlags[0] is left untouched.
void ResolveMaterialConstants(const VertexMaterialClass * material,
                              float (&matDiffuse)[4], float (&matAmbient)[4], float (&matEmissive)[4], float (&matSpecular)[4],
                              float (&vertexColorFlags)[4], float (&lightingEnabled)[4]);

// Each light is five float4 constants: direction toward the light, color, ambient, position and params.
// The w of direction, color, ambient and params is 1 for an enabled light. Params hold the inner radius,
// the range and the point light flag.
void ResolveLight(const LightClass & light,
                  float (&lightColor)[4], float (&lightAmbient)[4], float (&lightPosition)[4], float (&lightDir)[4], float (&lightParams)[4]);
void ClearLight(float (&lightDir)[4], float (&lightColor)[4], float (&lightAmbient)[4], float (&lightParams)[4]);

// Fills the four light slots from a light environment and mirrors them into the FixedFunctionState lights.
void ResolveLightEnvironment(LightEnvironmentClass * light_env,
                             float (&lightDirs)[4][4], float (&lightColors)[4][4], float (&lightAmbients)[4][4],
                             float (&lightPositions)[4][4], float (&lightParams)[4][4]);

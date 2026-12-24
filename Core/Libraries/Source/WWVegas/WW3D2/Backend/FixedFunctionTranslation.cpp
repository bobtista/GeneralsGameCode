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

#include "Backend/FixedFunctionTranslation.h"

#include "dx8wrapper.h"
#include "FixedFunctionState.h"
#include "RenderStateDefs.h"
#include "vertmaterial.h"
#include "WW3D2/light.h"
#include "WW3D2/lightenvironment.h"
#include "WW3D2/ww3d.h"
#include "WWMath/matrix4.h"
#include "WWMath/vector3.h"
#include "WWMath/wwmath.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <unordered_set>

namespace
{
auto MakeIdentityLegacyCacheMatrix()
{
    Matrix4x4 identity(true);
    return To_D3DMATRIX(identity);
}
}

// GenOnline @bugfix bobtista 13/12/2026 The uber shader cannot emulate every fixed-function texture stage state, so report each unsupported one once instead of drawing it wrong silently.
void ReportUnsupportedTextureStageState(TssUnsupportedKind kind, unsigned stage, unsigned state, unsigned value)
{
    static std::unordered_set<uint64_t> s_reported;
    const uint64_t key = (static_cast<uint64_t>(kind) << 56) | (static_cast<uint64_t>(stage) << 48)
        | (static_cast<uint64_t>(state) << 32) | value;
    if (!s_reported.insert(key).second)
    {
        return;
    }
    static const char * const kKindNames[] = { "operation", "argument", "result argument", "stage" };
    std::fprintf(stderr, "[bgfx] unsupported texture stage %s: stage=%u state=%u value=0x%x\n",
                 kKindNames[kind], stage, state, value);
    std::fflush(stderr);
}

float TextureOpToTssOp(unsigned stage, unsigned state, unsigned value)
{
    switch (value)
    {
        case RB_TEXOP_DISABLE:            return kTssDisable;
        case RB_TEXOP_SELECTARG1:         return kTssSelectArg1;
        case RB_TEXOP_SELECTARG2:         return kTssSelectArg2;
        case RB_TEXOP_MODULATE:           return kTssModulate;
        case RB_TEXOP_MODULATE2X:         return kTssModulate2x;
        case kLegacyTextureOpModulate4x:  return kTssModulate4x;
        case RB_TEXOP_ADD:                return kTssAdd;
        case RB_TEXOP_ADDSIGNED:          return kTssAddSigned;
        case RB_TEXOP_ADDSIGNED2X:        return kTssAddSigned2x;
        case RB_TEXOP_SUBTRACT:           return kTssSubtract;
        case RB_TEXOP_ADDSMOOTH:          return kTssAddSmooth;
        case kLegacyTextureOpBlendDiffuseAlpha: return kTssBlendDiffuseAlpha;
        case RB_TEXOP_BLENDTEXTUREALPHA:  return kTssBlendTexAlpha;
        case kLegacyTextureOpBlendFactorAlpha: return kTssBlendFactorAlpha;
        case kLegacyTextureOpBlendTextureAlphaPm: return kTssBlendTexAlphaPm;
        case RB_TEXOP_BLENDCURRENTALPHA:  return kTssBlendCurAlpha;
        case RB_TEXOP_MODULATEALPHA_ADDCOLOR: return kTssModAlphaAddColor;
        case kLegacyTextureOpModulateColorAddAlpha: return kTssModColorAddAlpha;
        case kLegacyTextureOpModulateInvAlphaAddColor: return kTssModInvAlphaAddColor;
        case kLegacyTextureOpModulateInvColorAddAlpha: return kTssModInvColorAddAlpha;
        case RB_TEXOP_DOTPRODUCT3:        return kTssDotProduct3;
        case RB_TEXOP_MULTIPLYADD:        return kTssMultiplyAdd;
        case kLegacyTextureOpLerp:        return kTssLerp;
        default:
            ReportUnsupportedTextureStageState(TSS_UNSUPPORTED_OPERATION, stage, state, value);
            return kTssSelectArg1;
    }
}

unsigned TextureArgToTssArgCode(unsigned stage, unsigned state, unsigned value)
{
    unsigned code = kTssArgCodeZero;
    switch (value & kTextureArgumentSelectMask)
    {
        case RB_TEXARG_DIFFUSE: code = kTssArgCodeDiffuse; break;
        case RB_TEXARG_CURRENT: code = kTssArgCodeCurrent; break;
        case RB_TEXARG_TEXTURE: code = kTssArgCodeTexture; break;
        case RB_TEXARG_TFACTOR: code = kTssArgCodeFactor; break;
        default:
            ReportUnsupportedTextureStageState(TSS_UNSUPPORTED_ARGUMENT, stage, state, value);
            break;
    }
    if (value & RB_TEXARG_COMPLEMENT)
    {
        code += kTssArgCodeComplement;
    }
    if (value & RB_TEXARG_ALPHAREPLICATE)
    {
        code += kTssArgCodeAlphaReplicate;
    }
    return code;
}

BlendFactor MapShaderSrcBlendToBackendBlend(ShaderClass::SrcBlendFuncType src)
{
    switch (src)
    {
        case ShaderClass::SRCBLEND_ZERO:                 return RB_BLEND_ZERO;
        case ShaderClass::SRCBLEND_ONE:                  return RB_BLEND_ONE;
        case ShaderClass::SRCBLEND_SRC_ALPHA:            return RB_BLEND_SRC_ALPHA;
        case ShaderClass::SRCBLEND_ONE_MINUS_SRC_ALPHA:  return RB_BLEND_INV_SRC_ALPHA;
        default:                                         return RB_BLEND_ONE;
    }
}

BlendFactor MapShaderDstBlendToBackendBlend(ShaderClass::DstBlendFuncType dst)
{
    switch (dst)
    {
        case ShaderClass::DSTBLEND_ZERO:                 return RB_BLEND_ZERO;
        case ShaderClass::DSTBLEND_ONE:                  return RB_BLEND_ONE;
        case ShaderClass::DSTBLEND_SRC_COLOR:            return RB_BLEND_SRC_COLOR;
        case ShaderClass::DSTBLEND_ONE_MINUS_SRC_COLOR:  return RB_BLEND_INV_SRC_COLOR;
        case ShaderClass::DSTBLEND_SRC_ALPHA:            return RB_BLEND_SRC_ALPHA;
        case ShaderClass::DSTBLEND_ONE_MINUS_SRC_ALPHA:  return RB_BLEND_INV_SRC_ALPHA;
        default:                                         return RB_BLEND_ZERO;
    }
}

CompareFunc MapShaderDepthCompareToBackendCompare(ShaderClass::DepthCompareType cmp)
{
    switch (cmp)
    {
        case ShaderClass::PASS_NEVER:    return RB_CMP_NEVER;
        case ShaderClass::PASS_LESS:     return RB_CMP_LESS;
        case ShaderClass::PASS_EQUAL:    return RB_CMP_EQUAL;
        case ShaderClass::PASS_LEQUAL:   return RB_CMP_LESS_EQUAL;
        case ShaderClass::PASS_GREATER:  return RB_CMP_GREATER;
        case ShaderClass::PASS_NOTEQUAL: return RB_CMP_NOT_EQUAL;
        case ShaderClass::PASS_GEQUAL:   return RB_CMP_GREATER_EQUAL;
        case ShaderClass::PASS_ALWAYS:   return RB_CMP_ALWAYS;
        default:                         return RB_CMP_LESS_EQUAL;
    }
}

FixedFunctionShaderState ResolveShaderState(const ShaderClass & shader)
{
    FixedFunctionShaderState state;
    state.srcBlend = MapShaderSrcBlendToBackendBlend(shader.Get_Src_Blend_Func());
    state.dstBlend = MapShaderDstBlendToBackendBlend(shader.Get_Dst_Blend_Func());
    state.alphaBlendEnabled = !(state.srcBlend == RB_BLEND_ONE && state.dstBlend == RB_BLEND_ZERO);
    state.colorWriteEnabled = shader.Get_Color_Mask() == ShaderClass::COLOR_WRITE_ENABLE;
    // TheSuperHackers @info bobtista 16/07/2026 ShaderClass::Invert_Backface_Culling
    // (retail shader.cpp honors it here) is deliberately ignored: its only live setter
    // is the legacy water mirror pass, which is compiled out on this backend
    // (W3DWater.cpp updateRenderTargetTextures), so CW is always correct.
    state.cullMode = shader.Get_Cull_Mode() == ShaderClass::CULL_MODE_ENABLE ? RB_CULL_CW : RB_CULL_NONE;
    state.depthTestEnabled = true;
    state.depthWriteEnabled = shader.Get_Depth_Mask() == ShaderClass::DEPTH_WRITE_ENABLE;
    state.depthFunc = MapShaderDepthCompareToBackendCompare(shader.Get_Depth_Compare());
    return state;
}

// Extract TSS operation IDs from ShaderClass preset bits.
// Maps the same logic as shader.cpp's Apply() into float IDs that the
// uber fragment shader evaluates at runtime.
//
// TSS op IDs must match the TSS_ #defines in fs_uber.sc.

void BuildTssOpsForShader(const ShaderClass & shader,
                          float * ops0, unsigned (*args)[2][3], float * atestRef, float * atestFunc)
{
    // GenOnline @bugfix bobtista 13/12/2026 Program both arguments of stages 0 and 1 exactly as ShaderClass::Apply does, so the uber shader no longer infers ARG2.
    float priColorOp  = kTssModulate;
    float priAlphaOp  = kTssModulate;
    unsigned priCArg1 = kTextureArgTexture;
    unsigned priCArg2 = kTextureArgDiffuse;
    unsigned priAArg1 = kTextureArgTexture;
    unsigned priAArg2 = kTextureArgDiffuse;
    float secColorOp  = kTssDisable;
    float secAlphaOp  = kTssDisable;
    unsigned secCArg1 = kTextureArgTexture;
    unsigned secCArg2 = kTextureArgCurrent;
    unsigned secAArg1 = kTextureArgTexture;
    unsigned secAArg2 = kTextureArgCurrent;

    if (shader.Get_Texturing() == ShaderClass::TEXTURING_ENABLE)
    {
        switch (shader.Get_Primary_Gradient())
        {
            case ShaderClass::GRADIENT_DISABLE:
                priColorOp = kTssSelectArg1;
                priAlphaOp = kTssSelectArg1;
                priCArg2   = kTextureArgCurrent;
                priAArg2   = kTextureArgCurrent;
                break;
            default:
            case ShaderClass::GRADIENT_MODULATE:
                break;
            case ShaderClass::GRADIENT_ADD:
                priColorOp = kTssAdd;
                break;
            case ShaderClass::GRADIENT_MODULATE2X:
                priColorOp = kTssModulate2x;
                break;
            case ShaderClass::GRADIENT_BUMPENVMAP:
            case ShaderClass::GRADIENT_BUMPENVMAPLUMINANCE:
                priColorOp = kTssSelectArg1;
                priAlphaOp = kTssSelectArg1;
                priCArg1   = kTextureArgDiffuse;
                priAArg1   = kTextureArgDiffuse;
                break;
        }

        switch (shader.Get_Post_Detail_Color_Func())
        {
            default:
            case ShaderClass::DETAILCOLOR_DISABLE:
                break;
            case ShaderClass::DETAILCOLOR_DETAIL:
                secColorOp = kTssSelectArg1;
                break;
            case ShaderClass::DETAILCOLOR_SCALE:
                secColorOp = kTssModulate;
                break;
            case ShaderClass::DETAILCOLOR_INVSCALE:
                secColorOp = kTssAddSmooth;
                break;
            case ShaderClass::DETAILCOLOR_ADD:
                secColorOp = kTssAdd;
                break;
            case ShaderClass::DETAILCOLOR_SUB:
                secColorOp = kTssSubtract;
                break;
            case ShaderClass::DETAILCOLOR_SUBR:
                secColorOp = kTssSubtract;
                secCArg1   = kTextureArgCurrent;
                secCArg2   = kTextureArgTexture;
                break;
            case ShaderClass::DETAILCOLOR_BLEND:
                secColorOp = kTssBlendTexAlpha;
                break;
            case ShaderClass::DETAILCOLOR_DETAILBLEND:
                secColorOp = kTssBlendCurAlpha;
                break;
            case ShaderClass::DETAILCOLOR_ADDSIGNED:
                secColorOp = kTssAddSigned;
                break;
            case ShaderClass::DETAILCOLOR_ADDSIGNED2X:
                secColorOp = kTssAddSigned2x;
                break;
            case ShaderClass::DETAILCOLOR_SCALE2X:
                secColorOp = kTssModulate2x;
                break;
            case ShaderClass::DETAILCOLOR_MODALPHAADDCOLOR:
                secColorOp = kTssModAlphaAddColor;
                secCArg1   = kTextureArgCurrent;
                secCArg2   = kTextureArgTexture;
                break;
        }

        switch (shader.Get_Post_Detail_Alpha_Func())
        {
            default:
            case ShaderClass::DETAILALPHA_DISABLE:
                break;
            case ShaderClass::DETAILALPHA_DETAIL:
                secAlphaOp = kTssSelectArg1;
                break;
            case ShaderClass::DETAILALPHA_SCALE:
                secAlphaOp = kTssModulate;
                break;
            case ShaderClass::DETAILALPHA_INVSCALE:
                secAlphaOp = kTssAddSmooth;
                break;
        }

        if (secColorOp != kTssDisable && secAlphaOp == kTssDisable)
        {
            secAlphaOp = kTssSelectArg2;
            secAArg2   = kTextureArgCurrent;
        }
        else if (secColorOp == kTssDisable && secAlphaOp != kTssDisable)
        {
            secColorOp = kTssSelectArg2;
            secCArg2   = kTextureArgCurrent;
        }
    }
    else
    {
        switch (shader.Get_Primary_Gradient())
        {
            case ShaderClass::GRADIENT_DISABLE:
                priColorOp = kTssDisable;
                priAlphaOp = kTssDisable;
                priCArg2   = kTextureArgCurrent;
                priAArg2   = kTextureArgCurrent;
                break;
            default:
            case ShaderClass::GRADIENT_MODULATE:
            case ShaderClass::GRADIENT_ADD:
                priColorOp = kTssSelectArg2;
                priAlphaOp = kTssSelectArg2;
                break;
        }
    }

    ops0[0] = priColorOp;
    ops0[1] = priAlphaOp;
    ops0[2] = secColorOp;
    ops0[3] = secAlphaOp;

    args[0][0][1] = priCArg1;
    args[0][0][2] = priCArg2;
    args[0][1][1] = priAArg1;
    args[0][1][2] = priAArg2;
    args[1][0][1] = secCArg1;
    args[1][0][2] = secCArg2;
    args[1][1][1] = secAArg1;
    args[1][1][2] = secAArg2;

    if (shader.Get_Alpha_Test() != ShaderClass::ALPHATEST_DISABLE)
    {
        if (shader.Get_Src_Blend_Func() == ShaderClass::SRCBLEND_ONE_MINUS_SRC_ALPHA)
        {
            *atestRef = 1.0f - kDefaultAlphaTestRef;
            *atestFunc = static_cast<float>(RB_CMP_LESS_EQUAL);
        }
        else
        {
            *atestRef = kDefaultAlphaTestRef;
            *atestFunc = static_cast<float>(RB_CMP_GREATER_EQUAL);
        }
    }
    else
    {
        *atestRef = 0.0f;
        *atestFunc = 0.0f;
    }
}

bool TssOpUsesArg(float op, unsigned argIndex)
{
    if (op < 0.5f)
    {
        return false;
    }
    if (op > 0.5f && op < 1.5f)
    {
        return argIndex == 1;
    }
    if (op > 1.5f && op < 2.5f)
    {
        return argIndex == 2;
    }
    if (op > kTssMultiplyAdd - 0.5f)
    {
        return true;
    }
    return argIndex != 0;
}

void PackTextureStageArgs(const float (&ops0)[4], const unsigned (&args)[2][2][3], const unsigned (&resultArg)[2],
                          unsigned stage2ColorOp, bool stage2Unemulated, float (&ops1)[4])
{
    const bool stage1Enabled = ops0[2] > 0.5f;
    for (unsigned stage = 0; stage < 2; ++stage)
    {
        const bool stageEnabled = (stage == 0) ? ops0[0] > 0.5f : stage1Enabled;
        for (unsigned channel = 0; channel < 2; ++channel)
        {
            const float op = ops0[stage * 2 + channel];
            static const unsigned kArgStates[2][3] = {
                { TSS::COLORARG0, TSS::COLORARG1, TSS::COLORARG2 },
                { TSS::ALPHAARG0, TSS::ALPHAARG1, TSS::ALPHAARG2 },
            };
            unsigned codes[3] = { 0, 0, 0 };
            for (unsigned index = 0; index < 3; ++index)
            {
                if (stageEnabled && TssOpUsesArg(op, index))
                {
                    codes[index] = TextureArgToTssArgCode(stage, kArgStates[channel][index], args[stage][channel][index]);
                }
            }
            ops1[stage * 2 + channel] = static_cast<float>(codes[1] + 32u * codes[2] + 1024u * codes[0]);
        }
        if (stageEnabled && resultArg[stage] != kTextureArgCurrent)
        {
            ReportUnsupportedTextureStageState(TSS_UNSUPPORTED_RESULT, stage, kLegacyTextureStageResultArg, resultArg[stage]);
        }
    }
    if (stage1Enabled && stage2ColorOp != kTextureOpDisable
        && stage2Unemulated)
    {
        ReportUnsupportedTextureStageState(TSS_UNSUPPORTED_STAGE, 2, TSS::COLOROP, stage2ColorOp);
    }
}

unsigned TextureAddressModeToLegacyStageState(RenderBackendTextureAddressMode mode)
{
    switch (mode)
    {
        case RB_TEXTURE_ADDRESS_CLAMP:
            return kTextureAddressClamp;
        case RB_TEXTURE_ADDRESS_BORDER:
            return kTextureAddressBorder;
        case RB_TEXTURE_ADDRESS_WRAP:
        default:
            return kTextureAddressWrap;
    }
}

unsigned TextureSampleFilterToLegacyStageState(RenderBackendTextureSampleFilter filter)
{
    switch (filter)
    {
        case RB_TEXTURE_SAMPLE_NONE:
            return kTextureSampleNone;
        case RB_TEXTURE_SAMPLE_POINT:
            return kTextureSamplePoint;
        case RB_TEXTURE_SAMPLE_ANISOTROPIC:
            return kTextureSampleAnisotropic;
        case RB_TEXTURE_SAMPLE_LINEAR:
        default:
            return kTextureSampleLinear;
    }
}


float GetTexcoordSource(unsigned texcoordGen)
{
    if (texcoordGen == kTexcoordGenCameraNormal)
    {
        return 1.0f;
    }
    if (texcoordGen == kTexcoordGenCameraReflection)
    {
        return 2.0f;
    }
    if (texcoordGen == kTexcoordGenCameraPosition)
    {
        return 3.0f;
    }
    return 0.0f;
}

void SetIdentityTextureTransform(float * row0, float * row1)
{
    row0[0] = 1.0f;
    row0[1] = 0.0f;
    row0[2] = 0.0f;
    row0[3] = 0.0f;
    row1[0] = 0.0f;
    row1[1] = 1.0f;
    row1[2] = 0.0f;
    row1[3] = 0.0f;
}

void ReadTextureTransform(unsigned stage, float * row0, float * row1)
{
    auto texMtx = MakeIdentityLegacyCacheMatrix();
    FixedFunctionState::Transform_Matrix(kTextureTransformStage0 + stage, texMtx);
    row0[0] = texMtx.m[0][0];
    row0[1] = texMtx.m[1][0];
    row0[2] = texMtx.m[2][0];
    row0[3] = texMtx.m[3][0];
    row1[0] = texMtx.m[0][1];
    row1[1] = texMtx.m[1][1];
    row1[2] = texMtx.m[2][1];
    row1[3] = texMtx.m[3][1];
}

// TheSuperHackers @feature bobtista 30/04/2026 Read column 2 of the texture
// matrix for projected 3-component stages - TexProjectClass uses
// this column (= ViewToPixel row 3 in MatrixMapperClass::Apply) as the
// projected W. The shader divides UV.xy by this value at vertex time.
void ReadTextureTransformZ(unsigned stage, float * rowZ)
{
    auto texMtx = MakeIdentityLegacyCacheMatrix();
    FixedFunctionState::Transform_Matrix(kTextureTransformStage0 + stage, texMtx);
    rowZ[0] = texMtx.m[0][2];
    rowZ[1] = texMtx.m[1][2];
    rowZ[2] = texMtx.m[2][2];
    rowZ[3] = texMtx.m[3][2];
}

void ResolveMaterialConstants(const VertexMaterialClass * material,
                              float (&matDiffuse)[4], float (&matAmbient)[4], float (&matEmissive)[4], float (&matSpecular)[4],
                              float (&vertexColorFlags)[4], float (&lightingEnabled)[4])
{
    if (material != nullptr)
    {
        Vector3 diffuse(1.0f, 1.0f, 1.0f);
        Vector3 ambient(1.0f, 1.0f, 1.0f);
        const VertexMaterialClass::ColorSourceType diffuseSource =
            const_cast<VertexMaterialClass *>(material)->Get_Diffuse_Color_Source();
        const VertexMaterialClass::ColorSourceType ambientSource =
            const_cast<VertexMaterialClass *>(material)->Get_Ambient_Color_Source();
        const VertexMaterialClass::ColorSourceType emissiveSource =
            const_cast<VertexMaterialClass *>(material)->Get_Emissive_Color_Source();
        if (diffuseSource == VertexMaterialClass::MATERIAL)
        {
            material->Get_Diffuse(&diffuse);
        }
        if (ambientSource == VertexMaterialClass::MATERIAL)
        {
            material->Get_Ambient(&ambient);
        }
        matDiffuse[0] = diffuse.X;
        matDiffuse[1] = diffuse.Y;
        matDiffuse[2] = diffuse.Z;
        matDiffuse[3] = material->Get_Opacity();
        matAmbient[0] = ambient.X;
        matAmbient[1] = ambient.Y;
        matAmbient[2] = ambient.Z;
        matAmbient[3] = 1.0f;
        vertexColorFlags[1] =
            (diffuseSource == VertexMaterialClass::COLOR1) ? 1.0f : 0.0f;
        vertexColorFlags[2] =
            (ambientSource == VertexMaterialClass::COLOR1) ? 1.0f : 0.0f;
        vertexColorFlags[3] =
            (emissiveSource == VertexMaterialClass::COLOR1) ? 1.0f : 0.0f;
        lightingEnabled[0] =
            (material->Get_Lighting()
             && FixedFunctionState::Lighting_Enabled(false)
             && !WW3D::Is_Coloring_Enabled()) ? 1.0f : 0.0f;

        Vector3 emissive(0.0f, 0.0f, 0.0f);
        material->Get_Emissive(&emissive);
        matEmissive[0] = emissive.X;
        matEmissive[1] = emissive.Y;
        matEmissive[2] = emissive.Z;
        matEmissive[3] = 0.0f;

        Vector3 specular(0.0f, 0.0f, 0.0f);
        material->Get_Specular(&specular);
        matSpecular[0] = specular.X;
        matSpecular[1] = specular.Y;
        matSpecular[2] = specular.Z;
        matSpecular[3] = material->Get_Shininess();
    }
    else
    {
        matDiffuse[0] = 1.0f;
        matDiffuse[1] = 1.0f;
        matDiffuse[2] = 1.0f;
        matDiffuse[3] = 1.0f;
        matAmbient[0] = 1.0f;
        matAmbient[1] = 1.0f;
        matAmbient[2] = 1.0f;
        matAmbient[3] = 1.0f;
        matEmissive[0] = 0.0f;
        matEmissive[1] = 0.0f;
        matEmissive[2] = 0.0f;
        matEmissive[3] = 0.0f;
        matSpecular[0] = 0.0f;
        matSpecular[1] = 0.0f;
        matSpecular[2] = 0.0f;
        matSpecular[3] = 1.0f;
        vertexColorFlags[1] = 0.0f;
        vertexColorFlags[2] = 0.0f;
        vertexColorFlags[3] = 0.0f;
        lightingEnabled[0] = 0.0f;
    }
}


void ResolveLight(const LightClass & light,
                  float (&lightColor)[4], float (&lightAmbient)[4], float (&lightPosition)[4], float (&lightDir)[4], float (&lightParams)[4])
{
    Vector3 color;
    light.Get_Diffuse(&color);
    color *= light.Get_Intensity();
    lightColor[0] = color.X;
    lightColor[1] = color.Y;
    lightColor[2] = color.Z;
    lightColor[3] = 1.0f;

    light.Get_Ambient(&color);
    color *= light.Get_Intensity();
    lightAmbient[0] = color.X;
    lightAmbient[1] = color.Y;
    lightAmbient[2] = color.Z;
    lightAmbient[3] = 1.0f;

    Vector3 position = light.Get_Position();
    lightPosition[0] = position.X;
    lightPosition[1] = position.Y;
    lightPosition[2] = position.Z;
    lightPosition[3] = 1.0f;

    Vector3 direction;
    light.Get_Spot_Direction(direction);
    lightDir[0] = -direction.X;
    lightDir[1] = -direction.Y;
    lightDir[2] = -direction.Z;
    lightDir[3] = 1.0f;

    lightParams[0] = 0.0f;
    lightParams[1] = light.Get_Attenuation_Range();
    // TheSuperHackers @info bobtista 16/07/2026 SPOT is approximated as a point light with no
    // cone falloff. This is latent: no spot LightClass is ever constructed in this game, and
    // this setter's only game caller sits in dead code (SimpleSceneClass::Customized_Render);
    // real lighting arrives through Set_Light_Environment, which folds spots CPU-side.
    lightParams[2] =
        (light.Get_Type() == LightClass::POINT || light.Get_Type() == LightClass::SPOT) ? 1.0f : 0.0f;
    lightParams[3] = 1.0f;
}

void ClearLight(float (&lightDir)[4], float (&lightColor)[4], float (&lightAmbient)[4], float (&lightParams)[4])
{
    lightDir[3] = 0.0f;
    lightColor[3] = 0.0f;
    lightAmbient[3] = 0.0f;
    lightParams[3] = 0.0f;
}

void ResolveLightEnvironment(LightEnvironmentClass * light_env,
                             float (&lightDirs)[4][4], float (&lightColors)[4][4], float (&lightAmbients)[4][4],
                             float (&lightPositions)[4][4], float (&lightParams)[4][4])
{
    // TheSuperHackers @bugfix bobtista 17/07/2026 Mirror the lights into
    // FixedFunctionState like the retail Set_Light chain did. The sorting
    // renderer snapshots FixedFunctionState per node and replays it at flush;
    // with the mirror missing every sorted node captured "no lights" and lit
    // translucent SORT meshes replayed with scene ambient only, darker than
    // the DX8 build. Encoding matches retail Set_Light_Environment (D3D
    // direction = -toward-light; point attenuation 0.1/irad and 8/orad^2,
    // range = orad) so the replay's inverse mapping recovers the same values.
    RenderStateStruct & rsLights = FixedFunctionState::Render_State();
    const int count = light_env->Get_Light_Count();
    for (int i = 0; i < 4; ++i)
    {
        LegacyFixedFunctionLight & mirrored = rsLights.Lights[i];
        std::memset(&mirrored, 0, sizeof(mirrored));
        rsLights.LightEnable[i] = (i < count);
        if (i < count)
        {
            const Vector3 & dir = light_env->Get_Light_Direction(i);
            lightDirs[i][0] = dir.X;
            lightDirs[i][1] = dir.Y;
            lightDirs[i][2] = dir.Z;
            lightDirs[i][3] = 1.0f; // enabled
            mirrored.Direction.x = -dir.X;
            mirrored.Direction.y = -dir.Y;
            mirrored.Direction.z = -dir.Z;
            if (light_env->isPointLight(i))
            {
                const Vector3 & dif = light_env->getPointDiffuse(i);
                const Vector3 & amb = light_env->getPointAmbient(i);
                const Vector3 & pos = light_env->getPointCenter(i);
                lightColors[i][0] = dif.X;
                lightColors[i][1] = dif.Y;
                lightColors[i][2] = dif.Z;
                lightAmbients[i][0] = amb.X;
                lightAmbients[i][1] = amb.Y;
                lightAmbients[i][2] = amb.Z;
                lightPositions[i][0] = pos.X;
                lightPositions[i][1] = pos.Y;
                lightPositions[i][2] = pos.Z;
                lightParams[i][0] = light_env->getPointIrad(i);
                lightParams[i][1] = light_env->getPointOrad(i);
                lightParams[i][2] = 1.0f;
                lightParams[i][3] = 1.0f;
                const float irad = light_env->getPointIrad(i);
                const float orad = light_env->getPointOrad(i);
                mirrored.Type = static_cast<decltype(mirrored.Type)>(1); // legacy D3DLIGHT_POINT
                mirrored.Position.x = pos.X;
                mirrored.Position.y = pos.Y;
                mirrored.Position.z = pos.Z;
                mirrored.Diffuse.r = dif.X;
                mirrored.Diffuse.g = dif.Y;
                mirrored.Diffuse.b = dif.Z;
                mirrored.Ambient.r = amb.X;
                mirrored.Ambient.g = amb.Y;
                mirrored.Ambient.b = amb.Z;
                mirrored.Range = orad;
                mirrored.Attenuation0 = 1.0f;
                mirrored.Attenuation1 = (WWMath::Fabs(irad - orad) < 1e-5f || irad <= 0.0f)
                    ? 0.0f : 0.1f / irad;
                mirrored.Attenuation2 = (orad > 0.0f) ? 8.0f / (orad * orad) : 0.0f;
            }
            else
            {
                const Vector3 & dif = light_env->Get_Light_Diffuse(i);
                lightColors[i][0] = dif.X;
                lightColors[i][1] = dif.Y;
                lightColors[i][2] = dif.Z;
                lightAmbients[i][0] = 0.0f;
                lightAmbients[i][1] = 0.0f;
                lightAmbients[i][2] = 0.0f;
                lightPositions[i][0] = 0.0f;
                lightPositions[i][1] = 0.0f;
                lightPositions[i][2] = 0.0f;
                lightParams[i][0] = 0.0f;
                lightParams[i][1] = 0.0f;
                lightParams[i][2] = 0.0f;
                lightParams[i][3] = 1.0f;
                mirrored.Type = D3DLIGHT_DIRECTIONAL;
                mirrored.Diffuse.r = dif.X;
                mirrored.Diffuse.g = dif.Y;
                mirrored.Diffuse.b = dif.Z;
            }
            lightColors[i][3] = 1.0f;
        }
        else
        {
            lightDirs[i][3] = 0.0f; // disabled
            lightColors[i][3] = 0.0f;
            lightAmbients[i][3] = 0.0f;
            lightParams[i][3] = 0.0f;
        }
    }
}

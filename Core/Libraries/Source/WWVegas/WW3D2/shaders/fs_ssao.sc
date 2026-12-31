$input v_texcoord0

// GenOnline @feature bobtista 30/12/2026 Screen-space ambient occlusion from the scene depth alone, after the SSAO of Ronin's
// GeneralsGameCode fork (SsaoRaw_ps.hlsl). The normal comes from the neighbouring depth texels and the kernel follows it.

#include <bgfx_shader.sh>

SAMPLER2D(s_sceneDepth, 1);

uniform vec4 u_ssaoParams;    // x = radius in world units, y = intensity
uniform vec4 u_ssaoProjScale; // projection matrix elements 0, 5, 8, 9
uniform vec4 u_ssaoProjDepth; // projection matrix elements 10, 11, 14
uniform vec4 u_ssaoViewport;  // xy = minimum, zw = size of the 3D viewport, 0..1 of the depth texture
uniform vec4 u_ssaoDepthSize; // xy = 1 / size, zw = size of the depth texture

#define SSAO_SAMPLES 12

float viewZ(vec2 uv)
{
	float d = texture2DLod(s_sceneDepth, uv, 0.0).x;
	return u_ssaoProjDepth.z / (d * u_ssaoProjDepth.y - u_ssaoProjDepth.x);
}

vec3 viewPosition(vec2 uv)
{
	float z = viewZ(uv);
	vec2 ndc = (uv - u_ssaoViewport.xy) / u_ssaoViewport.zw * 2.0 - 1.0;
#if !BGFX_SHADER_LANGUAGE_GLSL
	ndc.y = -ndc.y;
#endif
	return vec3((ndc * u_ssaoProjDepth.y - u_ssaoProjScale.zw) * z / u_ssaoProjScale.xy, z);
}

vec2 viewToUV(vec3 p)
{
	vec2 ndc = (p.xy * u_ssaoProjScale.xy + p.z * u_ssaoProjScale.zw) / (p.z * u_ssaoProjDepth.y);
#if !BGFX_SHADER_LANGUAGE_GLSL
	ndc.y = -ndc.y;
#endif
	return u_ssaoViewport.xy + (ndc * 0.5 + 0.5) * u_ssaoViewport.zw;
}

float occlusionAt(vec3 P, vec3 T, vec3 B, vec3 N, vec3 k)
{
	float radius = u_ssaoParams.x;
	vec3 S = P + (T * k.x + B * k.y + N * k.z) * radius;
	float sceneE = abs(viewZ(viewToUV(S)));
	// Only geometry within the radius counts, or a tower far in front would darken the ground behind it.
	float inRange = clamp(radius / max(abs(abs(P.z) - sceneE), 0.0001), 0.0, 1.0);
	return step(sceneE, abs(S.z) - radius * 0.02) * inRange;
}

void main()
{
	// A half resolution pixel centre sits on the border of two depth texels, so the lookup snaps to one of them.
	vec2 uv = (floor(v_texcoord0 * u_ssaoDepthSize.zw + 0.25) + 0.5) * u_ssaoDepthSize.xy;
	vec2 s = (uv - u_ssaoViewport.xy) / u_ssaoViewport.zw;
	if (s.x < 0.0 || s.x > 1.0 || s.y < 0.0 || s.y > 1.0 || texture2DLod(s_sceneDepth, uv, 0.0).x >= 0.99999)
	{
		gl_FragColor = vec4(1.0, 1.0, 1.0, 1.0);
		return;
	}

	vec2 stepX = vec2(u_ssaoDepthSize.x, 0.0);
	vec2 stepY = vec2(0.0, u_ssaoDepthSize.y);
	vec3 P = viewPosition(uv);
	vec3 Pr = viewPosition(uv + stepX) - P;
	vec3 Pl = P - viewPosition(uv - stepX);
	vec3 Pd = viewPosition(uv + stepY) - P;
	vec3 Pu = P - viewPosition(uv - stepY);
	// The smaller step on each axis keeps an edge from bending the normal.
	vec3 dx = abs(Pr.z) < abs(Pl.z) ? Pr : Pl;
	vec3 dy = abs(Pd.z) < abs(Pu.z) ? Pd : Pu;
	vec3 N = normalize(cross(dy, dx));
	if (dot(N, P) > 0.0)
	{
		N = -N;
	}

	vec2 pixel = floor(uv * u_ssaoDepthSize.zw);
	float angle = fract(sin(dot(pixel, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
	vec3 rnd = vec3(cos(angle), sin(angle), 0.0);
	vec3 T = normalize(rnd - N * dot(rnd, N));
	vec3 B = cross(N, T);

	float occlusion = 0.0;
	occlusion += occlusionAt(P, T, B, N, vec3( 0.087,  0.000, 0.050));
	occlusion += occlusionAt(P, T, B, N, vec3(-0.047,  0.043, 0.085));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.010, -0.119, 0.038));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.041,  0.054, 0.140));
	occlusion += occlusionAt(P, T, B, N, vec3(-0.181, -0.032, 0.080));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.154, -0.098, 0.179));
	occlusion += occlusionAt(P, T, B, N, vec3(-0.082,  0.304, 0.081));
	occlusion += occlusionAt(P, T, B, N, vec3(-0.150, -0.288, 0.244));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.441,  0.160, 0.175));
	occlusion += occlusionAt(P, T, B, N, vec3(-0.468,  0.194, 0.333));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.162, -0.346, 0.616));
	occlusion += occlusionAt(P, T, B, N, vec3( 0.230,  0.729, 0.385));

	float ao = clamp(1.0 - occlusion / float(SSAO_SAMPLES) * u_ssaoParams.y, 0.0, 1.0);
	gl_FragColor = vec4(ao, ao, ao, 1.0);
}

$input v_texcoord0

// GenOnline @feature bobtista 30/12/2026 One axis of the depth-aware blur over the ambient occlusion, after SsaoBlur_ps.hlsl of
// Ronin's GeneralsGameCode fork. A tap counts only while its depth is near the centre's, so occlusion stays inside object edges.

#include <bgfx_shader.sh>

SAMPLER2D(s_tex0, 0);
SAMPLER2D(s_sceneDepth, 1);

uniform vec4 u_ssaoBlurParams; // xy = one occlusion texel along the axis, z = depth tolerance as a share of the distance
uniform vec4 u_ssaoProjDepth;
uniform vec4 u_ssaoDepthSize;

float viewDistance(vec2 uv)
{
	vec2 texel = (floor(uv * u_ssaoDepthSize.zw + 0.25) + 0.5) * u_ssaoDepthSize.xy;
	float d = texture2DLod(s_sceneDepth, texel, 0.0).x;
	return abs(u_ssaoProjDepth.z / (d * u_ssaoProjDepth.y - u_ssaoProjDepth.x));
}

vec2 tap(vec2 uv, float centre, float tolerance, float weight)
{
	float w = weight * clamp(1.0 - abs(viewDistance(uv) - centre) / tolerance, 0.0, 1.0);
	return vec2(texture2DLod(s_tex0, uv, 0.0).x * w, w);
}

void main()
{
	float centre = viewDistance(v_texcoord0);
	float tolerance = max(centre * u_ssaoBlurParams.z, 0.0001);
	vec2 d = u_ssaoBlurParams.xy;
	vec2 sum = vec2(texture2DLod(s_tex0, v_texcoord0, 0.0).x, 1.0) * 0.2270270;
	sum += tap(v_texcoord0 + d, centre, tolerance, 0.1945946);
	sum += tap(v_texcoord0 - d, centre, tolerance, 0.1945946);
	sum += tap(v_texcoord0 + d * 2.0, centre, tolerance, 0.1216216);
	sum += tap(v_texcoord0 - d * 2.0, centre, tolerance, 0.1216216);
	sum += tap(v_texcoord0 + d * 3.0, centre, tolerance, 0.0540541);
	sum += tap(v_texcoord0 - d * 3.0, centre, tolerance, 0.0540541);
	sum += tap(v_texcoord0 + d * 4.0, centre, tolerance, 0.0162162);
	sum += tap(v_texcoord0 - d * 4.0, centre, tolerance, 0.0162162);
	float ao = sum.x / sum.y;
	gl_FragColor = vec4(ao, ao, ao, 1.0);
}

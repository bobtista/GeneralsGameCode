$input v_texcoord0

// GenOnline @feature bobtista 30/12/2026 One local light over the solid scene, after the local lights of Ronin's GeneralsGameCode
// fork (LocalLight_ps.hlsl). The position and the facing of each pixel come from the scene depth.

#include <bgfx_shader.sh>

SAMPLER2D(s_tex0, 0);       // the solid scene before any local light
SAMPLER2D(s_sceneDepth, 1);

uniform vec4 u_ssaoProjScale; // projection matrix elements 0, 5, 8, 9
uniform vec4 u_ssaoProjDepth; // projection matrix elements 10, 11, 14
uniform vec4 u_ssaoViewport;  // xy = minimum, zw = size of the 3D viewport, 0..1 of the depth texture
uniform vec4 u_ssaoDepthSize; // xy = 1 / size, zw = size of the depth texture
uniform vec4 u_localLight[4]; // position in view space, 1 / fade width; diffuse, inner radius; ambient, overbright; surface scale, view mode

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

void main()
{
	vec2 uv = v_texcoord0;
	if (texture2DLod(s_sceneDepth, uv, 0.0).x >= 0.99999)
	{
		discard;
	}

	vec3 P = viewPosition(uv);
	vec3 toLight = u_localLight[0].xyz - P;
	float dist = length(toLight);
	float x = clamp(1.0 - (dist - u_localLight[1].w) * u_localLight[0].w, 0.0, 1.0);
	float reach = x * x * x * (x * (x * 6.0 - 15.0) + 10.0);
	if (reach <= 0.0)
	{
		discard;
	}

	vec2 stepX = vec2(u_ssaoDepthSize.x, 0.0);
	vec2 stepY = vec2(0.0, u_ssaoDepthSize.y);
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

	float facing = clamp(dot(N, toLight / max(dist, 0.001)), 0.0, 1.0);
	vec3 light = (u_localLight[1].rgb * facing + u_localLight[2].rgb) * reach;
	vec3 result;
	if (u_localLight[3].w > 0.5)
	{
		result = light * 0.5;
	}
	else
	{
		// The scene is surface colour times the light of the map, so dividing that light out gives the surface to light again.
		vec3 scene = texture2DLod(s_tex0, uv, 0.0).rgb;
		vec3 surface = clamp(scene * u_localLight[3].rgb, 0.0, 1.0);
		vec3 ceiling = max(scene, surface * u_localLight[2].w);
		result = min(scene + surface * light, ceiling) - scene;
	}
	gl_FragColor = vec4(result, 0.0);
}

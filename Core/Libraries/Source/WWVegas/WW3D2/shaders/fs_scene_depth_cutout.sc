$input v_sceneDepth, v_texcoord0

// GenOnline @feature bobtista 30/12/2026 Scene depth for alpha-tested geometry, with the test of fs_shadow_caster.

#include <bgfx_shader.sh>

SAMPLER2D(s_tex0, 0);
uniform vec4 u_atestParams; // x = alpha ref

void main()
{
	if (texture2D(s_tex0, v_texcoord0).a < u_atestParams.x)
	{
		discard;
	}
	float depth = clamp(v_sceneDepth.x / max(v_sceneDepth.y, 1e-6), 0.0, 1.0);
	gl_FragColor = vec4(depth, depth, depth, 1.0);
}

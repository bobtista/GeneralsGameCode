$input a_position, a_texcoord0
$output v_sceneDepth, v_texcoord0

// GenOnline @feature bobtista 30/12/2026 Scene depth for alpha-tested geometry. It carries the base UV for the alpha test.

#include <bgfx_shader.sh>

void main()
{
	vec4 clip = mul(u_modelViewProj, vec4(a_position, 1.0));
	gl_Position = clip;
	v_sceneDepth = vec4(clip.z, clip.w, 0.0, 0.0);
	v_texcoord0 = a_texcoord0;
}

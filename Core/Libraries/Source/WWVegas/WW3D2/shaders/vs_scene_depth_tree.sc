$input a_position, a_normal, a_texcoord0
$output v_sceneDepth, v_texcoord0

// GenOnline @feature bobtista 30/12/2026 Scene depth for trees. The sway must match vs_trees, or the depth leaves the tree.

#include <bgfx_shader.sh>

#define MAX_SWAY_TYPES_PLUS1 11

uniform vec4 u_swayTable[MAX_SWAY_TYPES_PLUS1];

void main()
{
	float height = a_position.z - a_normal.z;
	int waveIdx = int(a_normal.x + 0.5);
	waveIdx = min(max(waveIdx, 0), MAX_SWAY_TYPES_PLUS1 - 1);
	vec4 wave = u_swayTable[waveIdx];
	vec4 clip = mul(u_modelViewProj, vec4(a_position + height * wave.xyz, 1.0));
	gl_Position = clip;
	v_sceneDepth = vec4(clip.z, clip.w, 0.0, 0.0);
	v_texcoord0 = a_texcoord0;
}

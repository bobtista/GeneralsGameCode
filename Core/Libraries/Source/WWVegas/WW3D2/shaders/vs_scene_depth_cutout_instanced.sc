$input a_position, a_texcoord0, i_data0, i_data1, i_data2, i_data3
$output v_sceneDepth, v_texcoord0

// GenOnline @feature bobtista 30/12/2026 Instanced form of vs_scene_depth_cutout.

#include <bgfx_shader.sh>

void main()
{
	mat4 worldMtx = mtxFromCols(i_data0, i_data1, i_data2, i_data3);
	vec4 clip = mul(u_viewProj, mul(worldMtx, vec4(a_position, 1.0)));
	gl_Position = clip;
	v_sceneDepth = vec4(clip.z, clip.w, 0.0, 0.0);
	v_texcoord0 = a_texcoord0;
}

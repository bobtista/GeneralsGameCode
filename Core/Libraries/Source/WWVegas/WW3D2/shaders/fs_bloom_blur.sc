$input v_texcoord0

// TheSuperHackers @feature bobtista 15/06/2026 Separable Gaussian blur for bloom.
// Run once horizontally then once vertically (direction from u_bloomBlurDir) over
// the half-res bright-pass target.

#include <bgfx_shader.sh>

SAMPLER2D(s_tex0, 0);

uniform vec4 u_bloomBlurDir; // xy = texel step in the blur direction

void main()
{
	// GenOnline @tweak bobtista 30/12/2026 A 33 texel Gaussian of sigma 5 in 17 linear reads, with the weights of the Ronin lamp glow.
	vec2 d = u_bloomBlurDir.xy;
	vec3 sum = texture2D(s_tex0, v_texcoord0).rgb * 0.079864;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 1.4850).rgb + texture2D(s_tex0, v_texcoord0 - d * 1.4850).rgb) * 0.152007;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 3.4651).rgb + texture2D(s_tex0, v_texcoord0 - d * 3.4651).rgb) * 0.124701;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 5.4452).rgb + texture2D(s_tex0, v_texcoord0 - d * 5.4452).rgb) * 0.087314;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 7.4256).rgb + texture2D(s_tex0, v_texcoord0 - d * 7.4256).rgb) * 0.052179;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 9.4061).rgb + texture2D(s_tex0, v_texcoord0 - d * 9.4061).rgb) * 0.026613;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 11.3870).rgb + texture2D(s_tex0, v_texcoord0 - d * 11.3870).rgb) * 0.011585;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 13.3682).rgb + texture2D(s_tex0, v_texcoord0 - d * 13.3682).rgb) * 0.004304;
	sum += (texture2D(s_tex0, v_texcoord0 + d * 15.3498).rgb + texture2D(s_tex0, v_texcoord0 - d * 15.3498).rgb) * 0.001364;
	gl_FragColor = vec4(sum, 1.0);
}

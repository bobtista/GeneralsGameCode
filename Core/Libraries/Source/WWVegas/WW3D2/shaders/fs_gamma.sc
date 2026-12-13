$input v_texcoord0

// GenOnline @feature bobtista 13/12/2026 Brightness pass. Maps each 8 bit channel of the frame through the 256 entry
// gamma ramp, as the hardware gamma ramp of retail does.

#include <bgfx_shader.sh>

SAMPLER2D(s_tex0, 0);
SAMPLER2D(s_gammaRamp, 1);

float rampLookup(float c)
{
	return texture2D(s_gammaRamp, vec2(c * (255.0 / 256.0) + (0.5 / 256.0), 0.5)).r;
}

void main()
{
	vec4 c = texture2D(s_tex0, v_texcoord0);
	gl_FragColor = vec4(rampLookup(c.r), rampLookup(c.g), rampLookup(c.b), 1.0);
}

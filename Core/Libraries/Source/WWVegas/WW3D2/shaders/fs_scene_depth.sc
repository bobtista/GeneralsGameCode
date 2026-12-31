$input v_sceneDepth

// TheSuperHackers @feature bobtista 27/04/2026 Write normalized scene
// depth into an R32F render target for future post effects and particles.

#include <bgfx_shader.sh>

void main()
{
	float depth = clamp(v_sceneDepth.x / max(v_sceneDepth.y, 1e-6), 0.0, 1.0);
	gl_FragColor = vec4(depth, depth, depth, 1.0);
}

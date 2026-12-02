//
// Module: CelestialEngine/Engine/Shaders
// File: CompositeFragment.frag
// Created by: Catalin Chirosca
// Created: 2026-11-26
// Updated by: Catalin Chirosca
// Updated: 2026-12-02
//

#version 450

// The scene texture: binding = Types::SCENE_COLOR_TEXTURE_SLOT, where ForwardRenderer binds it. In OpenGL the name is
// what OpenGlPipelineState points at that unit when the program links, so it stays "sceneColor".
layout (set = 0, binding = 0) uniform sampler2D sceneColor;

layout (location = 0) out vec4 outputColor;

// The sRGB curve (IEC 61966-2-1), the same formula as Types::LinearToSrgb, which the tests check: a straight segment
// near black, a 1/2.4 power above it. Clamped below at 0, where pow is undefined.
vec3 LinearToSrgb(vec3 linearColor) {
	linearColor = max(linearColor, vec3(0.0));
	vec3 low = linearColor * 12.92;
	vec3 high = 1.055 * pow(linearColor, vec3(1.0 / 2.4)) - 0.055;
	return mix(high, low, lessThanEqual(linearColor, vec3(0.0031308)));
}

void main() {
	// texelFetch, not texture(): integer coordinates, no filtering, no wrap - the scene texture has the size of the
	// framebuffer, so the texel under this pixel is the one at its coordinate. gl_FragCoord is in the backend's own
	// pixel convention (the compiler sees to that), the same one the scene texture was drawn with.
	// The scene target is sRGB, so the read hands back linear light; the swapchain is plain, so this is where the
	// frame is encoded for the screen - once, here, and nowhere else.
	vec4 scene = texelFetch(sceneColor, ivec2(gl_FragCoord.xy), 0);
	outputColor = vec4(LinearToSrgb(scene.rgb), scene.a);
}

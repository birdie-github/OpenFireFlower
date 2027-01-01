#pragma once

namespace fireflower::render {

// The host supplies the GLSL version and any required precision declarations.
inline constexpr char vertex_shader[] = R"(
layout(location=0) in vec4 centerRadius;
layout(location=1) in vec4 axisStretchGain;
layout(location=2) in vec4 colorHighlight;
layout(location=3) in vec2 halo;
layout(location=4) in uvec2 layersMask;
uniform vec2 extent;
out vec2 uv;
out vec3 light;
flat out int softMask;

// Offset along the optical axis, radius in short-side NDC units, gain.
const vec3 reflections[10] = vec3[10](
    vec3( 0.25, 0.026, 0.065), vec3( 0.50, 0.090, 0.014),
    vec3( 0.75, 0.045, 0.038), vec3( 1.00, 0.130, 0.012),
    vec3(-0.25, 0.055, 0.032), vec3(-0.55, 0.020, 0.080),
    vec3(-0.85, 0.115, 0.013), vec3(-1.15, 0.040, 0.044),
    vec3(-1.45, 0.075, 0.022), vec3(-1.75, 0.160, 0.009)
);

void main() {
    int layer = gl_VertexID / 6;
    const int strip[6] = int[6](0,1,2,2,1,3);
    int i = strip[gl_VertexID % 6];
    uv = vec2(i & 1, i >> 1);
    if (layer >= 4) {
        int index = layer - 4;
        vec3 ghost = reflections[index];
        vec2 source = centerRadius.xy / (extent * centerRadius.z);
        vec2 radius = ghost.y * min(extent.x, extent.y) / extent;
        gl_Position = vec4(source*ghost.x + (2.0*uv-1.0)*radius, 0.0, 1.0);
        softMask = (index == 1 || index == 6 || index == 9) ? 2 : 1;
        float attenuation = min(2.0, 20.0/(1.0+centerRadius.z));
        light = colorHighlight.rgb * (ghost.z*attenuation);
        return;
    }
    bool glow = layer == 3;
    softMask = (glow || layersMask.y != 0u) ? 1 : 0;
    if (uint(layer) >= layersMask.x) {
        gl_Position = vec4(2.0,2.0,0.0,1.0);
        light = vec3(0.0);
        return;
    }
    float m = layer < 2 ? axisStretchGain.z : 1.0;
    vec2 offset = i == 0 ? vec2(1,0) : i == 1 ? vec2(0,1) :
                  i == 2 ? vec2(0,-1) : vec2(-m,0);
    if (layer == 1)
        offset = i == 0 ? vec2(0.3,0) : i == 1 ? vec2(-0.3,0.3) :
                 i == 2 ? vec2(0.3,-0.3) : vec2(-0.8*m,0);
    vec2 axis = axisStretchGain.xy;
    vec2 delta = axis*offset.x + vec2(axis.y,-axis.x)*offset.y;
    vec2 position = centerRadius.xy + delta*(glow ? halo.x : centerRadius.w);
    gl_Position = vec4(position/extent, 0.0, centerRadius.z);
    float gain = glow ? halo.y : layer == 2 ? colorHighlight.w :
                 i == 3 ? 0.0 : axisStretchGain.w;
    light = colorHighlight.rgb*gain;
}
)";

inline constexpr char fragment_shader[] = R"(
in vec2 uv;
in vec3 light;
flat in int softMask;
out vec4 result;
void main() {
    vec2 p = 2.0*uv - 1.0;
    float r = length(p);
    float edge = max(fwidth(r), 0.0001);
    float fade = max(0.0, 1.0-r);
    float mask = softMask != 0 ? fade*fade : sqrt(max(0.0,1.0-r*r));
    if (softMask == 2)
        mask = 1.0 - smoothstep(0.0, 0.22, abs(r-0.78));
    result = vec4(light * mask * smoothstep(-0.5,0.5,(1.0-r)/edge), 0.0);
}
)";
} // namespace fireflower::render

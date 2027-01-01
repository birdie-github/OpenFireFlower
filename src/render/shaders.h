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

void main() {
    int layer = gl_VertexID / 6;
    const int strip[6] = int[6](0,1,2,2,1,3);
    int i = strip[gl_VertexID % 6];
    uv = vec2(i & 1, i >> 1);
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
    result = vec4(light * mask * smoothstep(-0.5,0.5,(1.0-r)/edge), 0.0);
}
)";
} // namespace fireflower::render

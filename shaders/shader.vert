#version 450 core

layout(std140, set = 0, binding = 0) uniform GlobalUniforms {
    layout(row_major) mat4 mvp;
    vec4 color;
    float time;
} global_uniforms;

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_color;

layout(location = 0) out vec3 out_color;

void main() {
    gl_Position = global_uniforms.mvp * vec4(in_position, 1);
    float pulse = sin(global_uniforms.time * in_position.x) * 0.5 + 0.5;
    out_color = in_color * vec3(pulse, 1, 1 - pulse) * global_uniforms.color.rgb;
}

#version 450 core

layout(std140, set = 0, binding = 0) uniform GlobalUniforms {
    layout(row_major) mat4 matrix;
    vec4 color;
} global_uniforms;

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_color;

layout(location = 0) out vec3 out_color;

void main() {
    gl_Position = global_uniforms.matrix * vec4(in_position, 1);
    out_color = in_color * global_uniforms.color.rgb;
}

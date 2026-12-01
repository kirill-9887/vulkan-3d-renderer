#version 450

layout (location = 0) in vec3 in_pos;

layout (std140, set = 0, binding = 0) uniform ShadowUniforms {
    mat4 shadow_proj;
};

layout (std140, set = 1, binding = 0) uniform ModelUniforms {
    mat4 model;
};

void main() {
    gl_Position = shadow_proj * model * vec4(in_pos, 1.0f);
}

#version 450 core

layout(std140, set = 0, binding = 0) uniform SceneUniform {
    mat4 view_proj;
    mat4 shadow_proj;
    vec4 camera_pos;
    vec4 ambient_light;
    vec4 directional_light_direction;
    vec4 directional_light;
    int point_lights_count;
    int spot_lights_count;
    float cone_len;
    int shadow_spots;
} scene_uniform;

struct PointLight {
    vec4 color;
    vec3 position;
    float pad;
};

layout(std430, set = 0, binding = 1) readonly buffer PointLightsBuffer {
    PointLight lights[];
} point_lights;

struct SpotLight {
    mat4 model_mtrx;
    mat4 shadow_proj;
    vec4 color_and_intensity;
    vec3 position;
    float inner_angle;
    vec3 direction;
    float outer_angle;
};

layout(std430, set = 0, binding = 2) readonly buffer SpotLightsBuffer {
    SpotLight lights[];
} spot_lights;

layout(std140, set = 1, binding = 0) uniform ModelUniform {
    mat4 model;
    vec4 albedo;
    vec4 specular_color;
    vec4 emissive_color;
    int special_type;
    int texture_idx;
    int specular_texture_idx;
    int emissive_texture_idx;
    int obj_id;
    float texture_scale;
} model_uniform;

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_color;
layout(location = 2) in vec3 in_norm;
layout(location = 3) in vec2 in_uv;

layout(location = 0) out vec3 out_pos;
layout(location = 1) out vec3 out_norm;
layout(location = 2) out vec3 out_base_color;
layout(location = 3) out vec2 out_uv;
layout(location = 4) out vec4 out_shadow_pos;

void main() {
    vec4 world_pos;
    switch (model_uniform.special_type) {
    case 0: {
        world_pos = model_uniform.model * vec4(in_pos, 1.0);
        out_norm = mat3(model_uniform.model) * in_norm;

        out_base_color = in_color * model_uniform.albedo.rgb;
        break;
    }
    case 1: {  // point light
        world_pos = vec4(in_pos * 0.1 + point_lights.lights[gl_InstanceIndex].position, 1.0);
        out_base_color = point_lights.lights[gl_InstanceIndex].color.xyz;
        
        out_norm = in_norm;
        break;
    }
    case 2:    // spot light inner
    case 3: {  // spot light outer
        SpotLight spot_light = spot_lights.lights[gl_InstanceIndex];
        if (model_uniform.special_type == 2 || spot_light.outer_angle > spot_light.inner_angle) {
            if (in_pos != vec3(0.0, 0.0, 0.0)) {
                float half_angle = ((model_uniform.special_type == 2) ? spot_light.inner_angle : spot_light.outer_angle) / 2;
                vec3 new_pos = in_pos;
                new_pos.x = 0.0;
                new_pos *= scene_uniform.cone_len * sin(half_angle);
                new_pos.x = scene_uniform.cone_len * cos(half_angle);
                world_pos = spot_light.model_mtrx * vec4(new_pos, 1.0);
            } else {
                world_pos = spot_light.model_mtrx * vec4(in_pos, 1.0);
            }
        } else {
            world_pos = vec4(0.0 / 0.0);
        }
        switch (model_uniform.special_type) {
        case 2:
            out_base_color = vec3(1.0, 1.0, 1.0);
            break;
        case 3:
            out_base_color = vec3(0.7, 0.7, 0.7);
            break;
        }
        
        out_norm = in_norm;
        break;
    }
    case 4: {  // spot light point
        SpotLight spot_light = spot_lights.lights[gl_InstanceIndex];
        world_pos = vec4(in_pos * 0.1 + spot_light.position, 1.0);
        out_base_color = spot_light.color_and_intensity.xyz;
        
        out_norm = in_norm;
        break;
    }
    default: {
        world_pos = vec4(in_pos, 1.0);
    }
    }

    out_pos = world_pos.xyz;
    out_uv = in_uv;
    out_shadow_pos = scene_uniform.shadow_proj * world_pos;

    gl_Position = scene_uniform.view_proj * world_pos;
}

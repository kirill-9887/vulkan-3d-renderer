#version 450

layout(std140, set = 0, binding = 0) uniform SceneUniform {
    mat4 view_proj;
    vec4 camera_pos;
    vec4 ambient_light;
    vec4 directional_light_direction;
    vec4 directional_light;
    int point_lights_count;
    int spot_lights_count;
} scene_uniform;

layout(std140, set = 1, binding = 0) uniform ModelUniform {
    mat4 model;
    vec4 albedo;
    vec4 specular_color;
    float time;
    int special_type;
} model_uniform;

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
    vec4 color_and_intensity;
    vec3 position;
    float inner_angle;
    vec3 direction;
    float outer_angle;
};

layout(std430, set = 0, binding = 2) readonly buffer SpotLightsBuffer {
    SpotLight lights[];
} spot_lights;

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_norm;
layout(location = 2) in vec3 in_base_color;

layout (location = 3) in vec2 f_uv;

layout (binding = 3) uniform sampler2D albedo_texture;

layout(location = 0) out vec4 out_color;

vec3 calc_diffuse_and_specular(
    vec3 base_color,
    vec3 specular_color,
    float specular_factor,
    vec3 light_color,
    vec3 normal,
    vec3 light_dir,
    vec3 view_dir,
    float intensity
) {
    float cos_th = max(0.0, dot(normal, light_dir));
    vec3 diffuse = cos_th * base_color;

    vec3 half_dir = normalize(light_dir + view_dir);
    float cos_phi = max(0.0, dot(normal, half_dir));
    float spec_pow = pow(cos_phi, specular_factor);
    vec3 specular = spec_pow * specular_color;

    vec3 diffuse_and_specular = light_color * intensity * (diffuse + specular);

    return diffuse_and_specular;
}

void main() {
    switch (model_uniform.special_type) {
    case 0: {
        vec4 texel = texture(albedo_texture, f_uv);
        out_color = vec4(texel.rgb, 1.0f);
        break;

        vec3 ambient = scene_uniform.ambient_light.w * scene_uniform.ambient_light.xyz * in_base_color;
        
        vec3 normal = normalize(in_norm);
        vec3 light_dir = normalize(-scene_uniform.directional_light_direction.xyz);
        vec3 view_dir = normalize(scene_uniform.camera_pos.xyz - in_pos);

        vec3 diffuse_and_specular = calc_diffuse_and_specular(
            in_base_color, model_uniform.specular_color.xyz, model_uniform.specular_color.w,
            scene_uniform.directional_light.xyz, normal, light_dir, view_dir, scene_uniform.directional_light.w
        );
        
        vec3 final_color = ambient + diffuse_and_specular;

        for (int i = 0; i < scene_uniform.point_lights_count; ++i) {
            PointLight light = point_lights.lights[i];
            
            vec3 light_vec = light.position - in_pos;
            float distance = length(light_vec);
            float attenuation = 1.0 / (distance * distance + 0.001);
            vec3 light_dir = normalize(light_vec);

            vec3 diffuse_and_specular = calc_diffuse_and_specular(
                in_base_color, model_uniform.specular_color.xyz, model_uniform.specular_color.w,
                light.color.xyz, normal, light_dir, view_dir, light.color.w
            );
            
            final_color += attenuation * diffuse_and_specular;
        }

        for (int i = 0; i < scene_uniform.spot_lights_count; ++i) {
            SpotLight light = spot_lights.lights[i];
            
            vec3 light_vec = light.position - in_pos;
            vec3 light_dir = normalize(light_vec);

            float cos_spot_frag = dot(light.direction, -light_dir);
            float cos_in = cos(light.inner_angle / 2);
            float cos_out = cos(light.outer_angle / 2);

            if (cos_spot_frag < min(cos_in, cos_out)) {
                continue;
            }

            float distance = length(light_vec);
            float attenuation = 1.0 / (distance * distance + 0.001);
            
            if (cos_spot_frag < cos_in) {
                attenuation *= pow((cos_spot_frag - cos_out) / (cos_in - cos_out), 2);
            }

            vec3 diffuse_and_specular = calc_diffuse_and_specular(
                in_base_color, model_uniform.specular_color.xyz, model_uniform.specular_color.w,
                light.color_and_intensity.xyz, normal, light_dir, view_dir, light.color_and_intensity.w
            );

            final_color += attenuation * diffuse_and_specular;
        }

        out_color = vec4(final_color / (final_color + 1.0), 1.0);
        break;
    }
    case 1: {  // point light
        out_color = vec4(in_base_color, 1.0);
        break;
    }
    case 2:     // spot light inner
    case 3:     // spot light outer
    case 4:  {  // spot light point
        out_color = vec4(in_base_color, 1.0);
        break;
    }
    default: {
        out_color = vec4(0.0, 0.0, 0.0, 1.0);
    }
    }
}
#version 450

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

layout(set = 0, binding = 3) uniform sampler2D textures[10];
layout(set = 0, binding = 4) uniform sampler2DShadow shadow_texture;
layout(set = 0, binding = 5) uniform sampler2DArrayShadow spot_shadow_texture;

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

layout(std140, push_constant) uniform PipelineConsts {
    bool non_trivial_sampling_enable;
    int non_trivial_sampling_obj_id;
    float time;
    float wave_speed;
    float wave_freq;
    float wave_amp;
};

layout(location = 0) in vec3 in_pos;
layout(location = 1) in vec3 in_norm;
layout(location = 2) in vec3 in_base_color;
layout(location = 3) in vec2 in_uv;
layout(location = 4) in vec4 in_shadow_pos;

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
    vec2 uv = in_uv * model_uniform.texture_scale;
    switch (model_uniform.special_type) {
    case 0: {
        vec3 color = in_base_color;
        if (non_trivial_sampling_enable && model_uniform.obj_id == non_trivial_sampling_obj_id) {            
            vec2 center = floor(uv) + vec2(0.5);
            vec2 to_center = uv - center;
            float distance = length(to_center);

            float wave = sin(distance * wave_freq - time * wave_speed);

            float attenuation = exp(-distance * 2.0); 

            vec2 uv1 = uv;
            if (distance > 0.0) {
                vec2 dir = normalize(to_center);
                uv1 += dir * wave * wave_amp * attenuation;
            }

            vec3 tex_color_1 = texture(textures[model_uniform.texture_idx], uv1).rgb;

            vec2 uv2 = uv;
            uv2.x += time * 0.1;
            uv2.y -= time * 0.1;
            vec3 tex_color_2 = texture(textures[model_uniform.texture_idx], uv2).rgb;

            vec3 tex_blended = tex_color_1 * 0.9 + tex_color_2 * 0.1;

            vec3 color_modulation = vec3(
                sin(time * 1.0) * 0.5 + 0.5,
                cos(time * 1.5) * 0.5 + 0.5,
                sin(time * 2.0) * 0.5 + 0.5
            );

            color = model_uniform.albedo.rgb * tex_blended * color_modulation;
        } else {
            vec3 texel = texture(textures[model_uniform.texture_idx], uv).rgb;
            color = texel * model_uniform.albedo.rgb;
        }

        vec3 ambient = scene_uniform.ambient_light.w * scene_uniform.ambient_light.xyz * color;
        
        vec3 normal = normalize(in_norm);
        vec3 light_dir = normalize(-scene_uniform.directional_light_direction.xyz);
        vec3 view_dir = normalize(scene_uniform.camera_pos.xyz - in_pos);

        vec3 diffuse_and_specular = calc_diffuse_and_specular(
            color,
            model_uniform.specular_color.xyz * texture(textures[model_uniform.specular_texture_idx], uv).rgb,
            model_uniform.specular_color.w,
            scene_uniform.directional_light.xyz,
            normal,
            light_dir,
            view_dir,
            scene_uniform.directional_light.w
        );
        
        float shadow = 1.0;
        vec3 shadow_pos_proj = in_shadow_pos.xyz / in_shadow_pos.w;
        if (shadow_pos_proj.z >= 0.0 && shadow_pos_proj.z <= 1.0) {
            shadow_pos_proj.xy = shadow_pos_proj.xy * 0.5 + 0.5;
            shadow = texture(shadow_texture, shadow_pos_proj);
        }
        vec3 final_color = ambient + shadow * diffuse_and_specular;

        for (int i = 0; i < scene_uniform.point_lights_count; ++i) {
            PointLight light = point_lights.lights[i];
            
            vec3 light_vec = light.position - in_pos;
            float distance = length(light_vec);
            float attenuation = 1.0 / (distance * distance + 0.001);
            vec3 light_dir = normalize(light_vec);

            vec3 diffuse_and_specular = calc_diffuse_and_specular(
                color, model_uniform.specular_color.xyz, model_uniform.specular_color.w,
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
                color, model_uniform.specular_color.xyz, model_uniform.specular_color.w,
                light.color_and_intensity.xyz, normal, light_dir, view_dir, light.color_and_intensity.w
            );

            float spot_shadow = 1.0;
            if (i < scene_uniform.shadow_spots) {
                vec4 spot_shadow_pos = light.shadow_proj * vec4(in_pos, 1.0);
                if (spot_shadow_pos.w > 0.0) {
                    vec3 spot_shadow_pos_proj = spot_shadow_pos.xyz / spot_shadow_pos.w;
                    spot_shadow_pos_proj.xy = spot_shadow_pos_proj.xy * 0.5 + 0.5;
                    if (spot_shadow_pos_proj.z >= 0.0 && spot_shadow_pos_proj.z <= 1.0) {
                        spot_shadow = texture(spot_shadow_texture, vec4(spot_shadow_pos_proj.xy, i, spot_shadow_pos_proj.z));
                    }
                }
            }

            final_color += attenuation * spot_shadow * diffuse_and_specular;
        }

        vec3 emissive_color = model_uniform.emissive_color.rgb * texture(textures[model_uniform.emissive_texture_idx], uv).rgb;
        final_color += model_uniform.emissive_color.w * emissive_color;

        out_color = vec4(final_color / (final_color + 1.0), 1.0);
        break;
    }
    case 1:     // point light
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
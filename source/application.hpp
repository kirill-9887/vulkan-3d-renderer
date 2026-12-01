#pragma once
#include "dodecahedron_mesh.hpp"
#include "graphics_internal.hpp"
#include "math_utils.hpp"
#include "projection_type.hpp"
#include "scene.hpp"
#include "scene_example.hpp"
#include "sphere_mesh.hpp"
#include "texture.hpp"

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cstdint>
#include <format>
#include <fstream>
#include <imgui.h>
#include <iostream>
#include <vector>

namespace application {

constexpr uint32_t shadow_map_size{ 4096 };
constexpr uint32_t max_spot_shadows{ 16 };

struct ShadowResources {
    VkFormat depth_image_format;
    VkImage depth_image;
    VmaAllocation depth_image_allocation;
    VkImageView depth_image_view;
    std::vector<VkImageView> layer_views;
    VkImageAspectFlags depth_aspect_mask;
};

struct ShadowSettings {
    float ortho_size{ 25.0f };
    float depth_bias_slope{ 1.0f };
};

struct alignas(16) ShadowUniform {
    glm::mat4 shadow_projection;
};

struct alignas(16) SceneUniform {
    glm::mat4 view_proj;
    glm::mat4 shadow_projection;
    alignas(16) glm::vec3 camera_pos;
    alignas(16) glm::vec4 ambient_light;
    alignas(16) glm::vec3 directional_light_direction;
    alignas(16) glm::vec4 directional_light;
    int32_t point_lights_count;
    int32_t spot_lights_count;
    float cone_len;
    int32_t shadow_spots;
};

struct ModelUniform {
    glm::mat4 model;
    glm::vec4 albedo;
    glm::vec4 specular_color;
    glm::vec4 emissive_color;
    int32_t special_type;
    int32_t texture_idx;
    int32_t specular_texture_idx;
    int32_t emissive_texture_idx;
    int32_t obj_id;
    float texture_scale;
    float pad2;
    float pad3;
};

struct PointLightData {
    glm::vec4 color_and_intensity;
    glm::vec3 position;
    float pad;
};

struct SpotLightData {
    glm::mat4 model_mtrx;
    glm::mat4 shadow_projection;
    glm::vec4 color_and_intensity;
    glm::vec3 position;
    float inner_angle;
    glm::vec3 direction;
    float outer_angle;
};

struct PipelineConsts {
    VkBool32 non_trivial_sampling_enable;
    uint32_t non_trivial_sampling_obj_id;
    float time;
    float wave_speed;
    float wave_freq;
    float wave_amp;
};

struct VulkanTexture {
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation allocation = VK_NULL_HANDLE;
    VkImageView view = VK_NULL_HANDLE;
    VkSampler sampler = VK_NULL_HANDLE;

    VkDeviceSize staging_offset{};
};

inline Scene scene{};
inline std::vector<Texture> src_textures{};

bool initialize();
void shutdown();

void update(double time);
void render(const graphics::internal::FrameData &fd);

} // namespace application
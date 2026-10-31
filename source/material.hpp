#pragma once

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Material {
    std::string name{};

    glm::vec4 albedo{ 1.0, 1.0, 1.0, 1.0 };
    uint32_t texture_idx{ 0 };

    glm::vec4 specular_color{ 1.0, 1.0, 1.0, 50 };
    uint32_t specular_texture_idx{ 1 };

    glm::vec4 emissive_color{ 1.0, 1.0, 1.0, 2.21 };
    uint32_t emissive_texture_idx{ 1 };

    float texture_scale{ 1.0f };
};
#pragma once
#include "animator.hpp"


#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Object {
    std::string name;
    glm::vec3 position{};
    glm::vec3 rotation{};
    glm::vec3 scale{ 1.0f, 1.0f, 1.0f };
    float scale_factor{1.0f};

    bool visible{true};
    uint32_t special_type{0};

    Animator animator;

    glm::mat4 get_translation_matrix() const;
    glm::mat4 get_rotation_matrix() const;
    glm::mat4 get_scale_matrix() const;

    glm::mat4 get_transform_matrix() const;
};
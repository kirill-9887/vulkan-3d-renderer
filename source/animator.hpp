#pragma once
#include "animation.hpp"
#include "math_utils.hpp"

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class Animator {
public:
    void update(double delta_time);

    glm::mat4 get_translation_mtrx() const;
    glm::mat4 get_rotation_mtrx() const;
    glm::mat4 get_scale_mtrx() const;

private:
    glm::mat4 translation_mtrx = glm::mat4(1.0f);
    glm::mat4 rotation_mtrx    = glm::mat4(1.0f);
    glm::mat4 scale_mtrx       = glm::mat4(1.0f);
    
    glm::vec3 translation_phase{};
    glm::vec3 rotation_phase{};
    glm::vec3 scale_phase{ 1.0f, 1.0f, 1.0f };

public:
    Animation animation;
    bool animation_enable{false};
    bool animation_running{true};
};
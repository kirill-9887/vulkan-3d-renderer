#pragma once
#include "math_utils.hpp"
#include "animator.hpp"

struct Entity {
    std::string name;
    math::Vec3 position{};
    math::Vec3 rotation{};
    math::Vec3 scale{ 1.0f, 1.0f, 1.0f };

    Animator animator;

    float color[4]{ 1.0f, 1.0f, 1.0f, 1.0f };

    math::Matrix4 get_transform_matrix() const;
};
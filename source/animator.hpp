#pragma once
#include "animation.hpp"
#include "math_utils.hpp"

class Animator {
public:
    void update(double delta_time);

    math::Matrix4 get_translation_mtrx() const;
    math::Matrix4 get_rotation_mtrx() const;
    math::Matrix4 get_scale_mtrx() const;

private:
    math::Matrix4 translation_mtrx = math::Matrix4::Identity();
    math::Matrix4 rotation_mtrx    = math::Matrix4::Identity();
    math::Matrix4 scale_mtrx       = math::Matrix4::Identity();
    
    math::Vec3 translation_phase{};
    math::Vec3 rotation_phase{};
    math::Vec3 scale_phase{ 1.0f, 1.0f, 1.0f };

public:
    Animation animation;
    bool animation_enable{false};
    bool animation_running{true};
};
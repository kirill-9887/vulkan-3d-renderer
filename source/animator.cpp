#include "animator.hpp"

void Animator::update(double delta_time) {
    if (!animation_enable || !animation_running) {
        return;
    }
    const float dt = static_cast<float>(delta_time);
    for (int i{}; i < 3; ++i) {
        translation_phase[i] += dt * animation.translation_speed[i];
        rotation_phase[i]    += dt * animation.rotation_speed[i];
        scale_phase[i]       += dt * animation.scale_speed[i];
        translation_phase[i]  = std::fmod(translation_phase[i], 2.0f * math::PI);
        rotation_phase[i]     = std::fmod(rotation_phase[i], 2.0f * math::PI);
        scale_phase[i]        = std::fmod(scale_phase[i], 2.0f * math::PI);
    }
    auto evaluate_axis = [](FuncType type, float phase, float k = 1.0f) {
        switch (type) {
        case FuncType::SIN:
            return k * std::sinf(phase);
        case FuncType::COS:
            return k * std::cosf(phase);
        default:
            return 0.0f;
        }
    };
    translation_mtrx = math::Matrix4::Translate(math::Vec3(
		evaluate_axis(animation.translation_func[0], translation_phase[0], animation.translation_k[0]),
		evaluate_axis(animation.translation_func[1], translation_phase[1], animation.translation_k[1]),
		evaluate_axis(animation.translation_func[2], translation_phase[2], animation.translation_k[2])));
    rotation_mtrx =
        math::Matrix4::RotateY(rotation_phase[1]) *
        math::Matrix4::RotateX(rotation_phase[0]) *
		math::Matrix4::RotateZ(rotation_phase[2]);
    scale_mtrx = math::Matrix4::Scale(math::Vec3(
		std::abs(evaluate_axis(animation.scale_func[0], scale_phase[0])),
		std::abs(evaluate_axis(animation.scale_func[1], scale_phase[1])),
		std::abs(evaluate_axis(animation.scale_func[2], scale_phase[2]))));
}

math::Matrix4 Animator::get_translation_mtrx() const {
    return animation_enable ? translation_mtrx : math::Matrix4::Identity();
}

math::Matrix4 Animator::get_rotation_mtrx() const {
    return animation_enable ? rotation_mtrx : math::Matrix4::Identity();
}

math::Matrix4 Animator::get_scale_mtrx() const {
    return animation_enable ? scale_mtrx : math::Matrix4::Identity();
}
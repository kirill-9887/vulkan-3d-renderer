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

    translation_mtrx = glm::translate(glm::mat4(1.0f), glm::vec3(
		evaluate_axis(animation.translation_func[0], translation_phase[0], animation.translation_k[0]),
		evaluate_axis(animation.translation_func[1], translation_phase[1], animation.translation_k[1]),
		evaluate_axis(animation.translation_func[2], translation_phase[2], animation.translation_k[2])));
    
    const glm::mat4 rotY = glm::rotate(glm::mat4(1.0f), rotation_phase[1], glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 rotX = glm::rotate(glm::mat4(1.0f), rotation_phase[0], glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::mat4 rotZ = glm::rotate(glm::mat4(1.0f), rotation_phase[2], glm::vec3(0.0f, 0.0f, 1.0f));
    rotation_mtrx = rotZ * rotX * rotY;
    
    scale_mtrx = glm::scale(glm::mat4(1.0f), glm::vec3(
		std::abs(evaluate_axis(animation.scale_func[0], scale_phase[0])),
		std::abs(evaluate_axis(animation.scale_func[1], scale_phase[1])),
		std::abs(evaluate_axis(animation.scale_func[2], scale_phase[2]))));
}

glm::mat4 Animator::get_translation_mtrx() const {
    return animation_enable ? translation_mtrx : glm::mat4(1.0f);
}

glm::mat4 Animator::get_rotation_mtrx() const {
    return animation_enable ? rotation_mtrx : glm::mat4(1.0f);
}

glm::mat4 Animator::get_scale_mtrx() const {
    return animation_enable ? scale_mtrx : glm::mat4(1.0f);
}
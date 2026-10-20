#include "object.hpp"

glm::mat4 Object::get_translation_matrix() const {
    const auto translation_mtrx = animator.get_translation_mtrx() *
        glm::translate(glm::mat4(1.0f), position);
    return translation_mtrx;
}

glm::mat4 Object::get_rotation_matrix() const {
    const glm::mat4 rotY = glm::rotate(glm::mat4(1.0f), -rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 rotX = glm::rotate(glm::mat4(1.0f), -rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::mat4 rotZ = glm::rotate(glm::mat4(1.0f), -rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    const glm::mat4 rotate_mtrx = animator.get_rotation_mtrx() * rotZ * rotX * rotY;
    return rotate_mtrx;
}

glm::mat4 Object::get_scale_matrix() const {
    const auto scale_mtrx = animator.get_scale_mtrx() *
        glm::scale(glm::mat4(1.0f), scale_factor * scale);
    return scale_mtrx;
}

glm::mat4 Object::get_transform_matrix() const {
    const auto translation_mtrx = get_translation_matrix();
    const auto rotate_mtrx = get_rotation_matrix();
    const auto scale_mtrx = get_scale_matrix();
    return translation_mtrx * rotate_mtrx * scale_mtrx;
}
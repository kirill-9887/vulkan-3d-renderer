#include "camera.hpp"

glm::mat4 Camera::get_inverse_transform_matrix() const {
    const auto translation_mtrx_inv = glm::translate(glm::mat4(1.0f), -position);

    const glm::mat4 rotY_inv = glm::rotate(glm::mat4(1.0f), rotation.y, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::mat4 rotX_inv = glm::rotate(glm::mat4(1.0f), rotation.x, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::mat4 rotZ_inv = glm::rotate(glm::mat4(1.0f), rotation.z, glm::vec3(0.0f, 0.0f, 1.0f));
    const glm::mat4 rotate_mtrx_inv = rotY_inv * rotX_inv * rotZ_inv;

    const auto scale_mtrx_inv = glm::scale(glm::mat4(1.0f), 1.0f / scale);

    const auto transform_matrix_inv = scale_mtrx_inv * rotate_mtrx_inv * translation_mtrx_inv;
    
    return transform_matrix_inv;
}
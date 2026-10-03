#include "entity.hpp"

math::Matrix4 Entity::get_transform_matrix() const {
    const auto translation_mtrx = animator.get_translation_mtrx() *
        math::Matrix4::Translate(position);
    const auto rotate_mtrx = animator.get_rotation_mtrx() *
        math::Matrix4::RotateY(rotation.y) *
        math::Matrix4::RotateX(rotation.x) *
        math::Matrix4::RotateZ(rotation.z);
    const auto scale_mtrx = animator.get_scale_mtrx() *
        math::Matrix4::Scale(scale);
    return translation_mtrx * rotate_mtrx * scale_mtrx;
}
#pragma once
#include "entity.hpp"

struct Camera : Entity {
    glm::mat4 get_inverse_transform_matrix() const;
};
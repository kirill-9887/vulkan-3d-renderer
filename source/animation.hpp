#pragma once

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

enum class FuncType {
    SIN,
    COS,
};

struct Animation {
    glm::vec3 translation_speed{ 0.0f, 0.0f, 0.0f };
    glm::vec3 rotation_speed{ 0.0f, 0.45f, 0.0f };
    glm::vec3 scale_speed{ 0.0f, 0.0f, 0.0f };

    glm::vec3 translation_k{ 1.0f, 1.0f, 1.0f };

    FuncType translation_func[3]{};
    FuncType rotation_func[3]{};
    FuncType scale_func[3]{};
};
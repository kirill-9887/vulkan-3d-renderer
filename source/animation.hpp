#pragma once
#include "math_utils.hpp"

enum class FuncType {
    SIN,
    COS,
};

struct Animation {
    math::Vec3 translation_speed{ 1.0f, 1.0f, 1.0f };
    math::Vec3 rotation_speed{ 1.0f, 1.0f, 1.0f };
    math::Vec3 scale_speed{ 0.0f, 0.0f, 0.0f };

    math::Vec3 translation_k{ 1.0f, 1.0f, 1.0f };

    FuncType translation_func[3]{};
    FuncType rotation_func[3]{};
    FuncType scale_func[3]{};
};
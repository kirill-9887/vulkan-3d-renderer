#pragma once
#include "mesh.hpp"
#include "math_utils.hpp"

struct ConeMesh : public Mesh {
    ConeMesh(float height = 2.0f, float radius = 1.0f, int segments = 32);
    virtual ~ConeMesh() = default;
};
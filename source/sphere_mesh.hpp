#pragma once
#include "mesh.hpp"

struct SphereMesh : public Mesh {
    SphereMesh(unsigned int sectors = 32, unsigned int stacks = 16);
    virtual ~SphereMesh() = default;
};

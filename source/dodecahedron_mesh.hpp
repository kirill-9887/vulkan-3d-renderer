#pragma once
#include "mesh.hpp"
#include <glm/gtc/constants.hpp>

struct DodecahedronMesh : public Mesh {
    DodecahedronMesh();
    virtual ~DodecahedronMesh() = default;
};
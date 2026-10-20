#pragma once
#include "object.hpp"
#include "mesh.hpp"

struct LightSource : public Object {
    glm::vec4 color_and_intensity{ 1.0f, 1.0f, 1.0f, 1.0f };

    virtual const Mesh& getMarkerMesh() const = 0;
};
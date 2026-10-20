#pragma once
#include "light_source.hpp"
#include "cube_mesh.hpp"

struct DirectionalLight : public LightSource {
    const Mesh& getMarkerMesh() const override;
};
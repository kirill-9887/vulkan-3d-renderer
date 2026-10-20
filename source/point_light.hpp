#pragma once
#include "light_source.hpp"
#include "cube_mesh.hpp"
#include "material.hpp"

struct PointLight : public LightSource {
    static constexpr uint32_t SPECIAL_TYPE{1};
    
    PointLight();

    const Mesh& getMarkerMesh() const override;
};
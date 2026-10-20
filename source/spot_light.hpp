#pragma once
#include "light_source.hpp"
#include "cone_mesh.hpp"
#include "material.hpp"

struct SpotLight : public LightSource {
    static constexpr uint32_t SPECIAL_TYPE{2};

    float inner_angle{3.14f / 8};
    float outer_angle{3.14f / 4};
    
    SpotLight();

    const Mesh& getMarkerMesh() const override;
};
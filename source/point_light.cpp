#include "point_light.hpp"

PointLight::PointLight() {
    special_type = SPECIAL_TYPE;
}

const Mesh& PointLight::getMarkerMesh() const {
    static const CubeMesh instance{};
    return instance;
}
#include "directional_light.hpp"

const Mesh& DirectionalLight::getMarkerMesh() const {
    static const CubeMesh instance;
    return instance;
}
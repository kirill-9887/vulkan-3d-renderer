#include "spot_light.hpp"

SpotLight::SpotLight() {
    special_type = SPECIAL_TYPE;
}

const Mesh& SpotLight::getMarkerMesh() const {
    static const ConeMesh instance{};
    return instance;
}
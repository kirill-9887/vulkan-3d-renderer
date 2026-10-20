#pragma once
#include "object.hpp"
#include "mesh.hpp"
#include "material.hpp"

struct Entity : public Object {
    static constexpr uint32_t no_id{std::numeric_limits<uint32_t>::max()};

    uint32_t mesh_id{no_id};
    uint32_t material_id{no_id};    
};
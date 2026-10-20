#pragma once
#include "vertex.hpp"

#include <vector>
#include <cstdint>
#include <string>

struct Mesh {
    std::string name{};
    std::vector<Vertex> vertices{};
    std::vector<uint32_t> indices{};

    uint32_t vertices_offset{};
    uint32_t indices_offset{};
};
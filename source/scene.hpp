#pragma once
#include "camera.hpp"
#include "directional_light.hpp"
#include "entity.hpp"
#include "material.hpp"
#include "mesh.hpp"
#include "point_light.hpp"
#include "projection_type.hpp"
#include "spot_light.hpp"

#include <cstdint>
#include <vector>

struct VertexesInfo {
    std::vector<Vertex> vertices{};
    std::vector<uint32_t> vertex_offsets{};
    std::vector<uint32_t> indices{};
    std::vector<uint32_t> index_offsets{};
};

enum class ObjectSpecialType : uint32_t {
    NON_SPECIAL = 0u,
    POINT_LIGHT_MARKER,
    SPOT_LIGHT_INNER_MARKER,
    SPOT_LIGHT_OUTER_MARKER,
    SPOT_LIGHT_POINT_MARKER,
};

struct Scene {
    static constexpr auto forward = glm::vec3(1.0f, 0.0f, 0.0f);
    static constexpr size_t MAX_LIGHTS{ 128 };

    static constexpr size_t BASE_MATERIAL_ID{ 0 };

    Camera camera{};
    float view_size{ 2 };
    float view_near{ 0.1f };
    float view_far{ 100 };
    float fov_deg{ 90 };
    ProjectionType projection_type{ ProjectionType::PERSPECTIVE };

    std::vector<Mesh> meshes{};
    std::vector<Material> materials{};
    std::vector<Entity> objects{};

    glm::vec4 ambient_light{ 1.0f, 1.0f, 1.0f, 1.0f };
    DirectionalLight directional_light{};
    std::vector<PointLight> point_lights{};
    std::vector<SpotLight> spot_lights{};
    float spot_light_cone_size{ 1.0f };

    bool point_lights_visible{ true };
    bool spot_lights_visible{ true };

    bool non_trivial_sampling_enable{ true };
    uint32_t non_trivial_sampling_obj_id{ 0 };
    float wave_speed{ 3.0f };
    float wave_freq{ 40.0f };
    float wave_amp{ 0.02f };

    float time{};

    Scene();

    VertexesInfo get_vertexes_info();
};
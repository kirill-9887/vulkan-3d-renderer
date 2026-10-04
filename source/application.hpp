#pragma once

#include "graphics_internal.hpp"
#include "entity.hpp"
#include "math_utils.hpp"
#include "projection_type.hpp"

#include <imgui.h>
#include <vector>
#include <fstream>
#include <iostream>
#include <format>

namespace application {

struct Vertex {
    math::Vec3 pos;
    math::Vec3 color;
};

struct alignas(16) GlobalUniforms {
	float mvp[4][4];
	float color[4];
    float time[4];
};

struct ObjectData {
    VkBuffer uniform_buffer{VK_NULL_HANDLE};
    VmaAllocation uniform_buffer_allocation{};
    GlobalUniforms* mapped_memory{};
    VkDescriptorSet descriptor_set{VK_NULL_HANDLE};
};

inline std::vector<ObjectData> object_resources;

inline std::vector<Entity> objects{
    {
        .name     = "Regular dodecahedron 1",
		.position = { -2.0f, 0.0f, 5.0f },
	},
    {
        .name     = "Regular dodecahedron 2",
		.position = { 0.0f, 0.0f, 5.0f },
	},
    {
        .name     = "Regular dodecahedron 3",
		.position = { 2.0f, 0.0f, 5.0f },
	},
};

constexpr float VIEW_SIZE{2};
constexpr float VIEW_NEAR{0.1f};
constexpr float VIEW_FAR{100};

inline ProjectionType projection_type = ProjectionType::PERSPECTIVE;
inline float fov_deg{50};

bool initialize();
void shutdown();

void update(double time);
void render(const graphics::internal::FrameData& fd);

} // namespace application
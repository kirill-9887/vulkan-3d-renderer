#include "cone_mesh.hpp"
#include <cmath>

ConeMesh::ConeMesh(float height, float radius, int segments) {
    name = "Cone mesh";

    glm::vec3 apex = { 0.0f, 0.0f, 0.0f };
    vertices.push_back({ apex, { 1.0f, 1.0f, 1.0f }, { -1.0f, 0.0f, 0.0f } });

    int ext_apex_idx = 0;
    int start_ext_idx = static_cast<int>(vertices.size());

    for (int i = 0; i < segments; ++i) {
        float angle = 2.0f * M_PI * i / segments;
        float y = radius * std::cos(angle);
        float z = radius * std::sin(angle);
        glm::vec3 p = { height, y, z };
        
        float lateral_len = std::sqrt(height * height + radius * radius);
        glm::vec3 normal = { radius / lateral_len, (y / radius) * (height / lateral_len), (z / radius) * (height / lateral_len) };
        
        vertices.push_back({ p, { 1.0f, 1.0f, 1.0f }, normal });
    }

    for (int i = 0; i < segments; i += 2) {
        int current = start_ext_idx + i;
        int next = start_ext_idx + (i + 1) % segments;

        indices.push_back(ext_apex_idx);
        indices.push_back(next);
        indices.push_back(current);
    }

    int int_apex_idx = static_cast<int>(vertices.size());
    vertices.push_back({ apex, { 1.0f, 1.0f, 1.0f }, { 1.0f, 0.0f, 0.0f } });

    int start_int_idx = static_cast<int>(vertices.size());

    for (int i = 0; i < segments; ++i) {
        float angle = 2.0f * M_PI * i / segments;
        float y = radius * std::cos(angle);
        float z = radius * std::sin(angle);
        glm::vec3 p = { height, y, z };
        
        float lateral_len = std::sqrt(height * height + radius * radius);
        glm::vec3 normal = { -radius / lateral_len, -(y / radius) * (height / lateral_len), -(z / radius) * (height / lateral_len) };
        
        vertices.push_back({ p, { 1.0f, 1.0f, 1.0f }, normal });
    }

    for (int i = 0; i < segments; i += 2) {
        int current = start_int_idx + i;
        int next = start_int_idx + (i + 1) % segments;

        indices.push_back(int_apex_idx);
        indices.push_back(current);
        indices.push_back(next);
    }
}

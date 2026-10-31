#include "plane_mesh.hpp"

PlaneMesh::PlaneMesh() {
    name = "Plane mesh";
    std::vector<glm::vec3> points = {
        { -15.0f, 0.0f, -15.0f },
        { -15.0f, 0.0f, 15.0f },
        { 15.0f, 0.0f, 15.0f },
        { 15.0f, 0.0f, -15.0f },
    };

    glm::vec3 normal = { 0.0f, -1.0f, 0.0f };
    glm::vec3 color = { 1.0f, 1.0f, 1.0f };

    std::vector<glm::vec2> uvs = {
        { 0.0f, 0.0f },
        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f },
    };

    for (int i{}; i < points.size(); ++i) {
        vertices.push_back({ points[i], color, normal, uvs[i] });
    }

    indices.push_back(2);
    indices.push_back(1);
    indices.push_back(0);

    indices.push_back(3);
    indices.push_back(2);
    indices.push_back(0);
}

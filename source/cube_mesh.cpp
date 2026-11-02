#include "cube_mesh.hpp"

CubeMesh::CubeMesh() {
    name = "Cube mesh";

    std::vector<glm::vec3> points = {
        { -1, -1, -1 }, { -1, -1, 1 }, { -1, 1, -1 }, { -1, 1, 1 },
        { 1, -1, -1 },  { 1, -1, 1 },  { 1, 1, -1 },  { 1, 1, 1 },
    };

    const int FACES_COUNT{ 6 };
    const int POINTS_ON_FACE{ 4 };

    static const int face_indices[FACES_COUNT][POINTS_ON_FACE] = {
        { 0, 1, 3, 2 }, { 5, 4, 6, 7 }, { 4, 0, 2, 6 },
        { 1, 5, 7, 3 }, { 0, 4, 5, 1 }, { 2, 3, 7, 6 },
    };

    static const glm::vec3 face_normals[FACES_COUNT] = {
        { -1.0f, 0.0f, 0.0f }, { 1.0f, 0.0f, 0.0f },  { 0.0f, 0.0f, -1.0f },
        { 0.0f, 0.0f, 1.0f },  { 0.0f, -1.0f, 0.0f }, { 0.0f, 1.0f, 0.0f },
    };

    static const glm::vec2 uv_coords[POINTS_ON_FACE] = {
        { 0.0f, 1.0f },
        { 1.0f, 1.0f },
        { 1.0f, 0.0f },
        { 0.0f, 0.0f },
    };

    int vertex_counter = 0;

    for (int i = 0; i < FACES_COUNT; ++i) {
        for (int j = 0; j < POINTS_ON_FACE; ++j) {
            glm::vec3 p = points[face_indices[i][j]];
            glm::vec3 c = { (p.x + 1.0f) * 0.5f, (p.y + 1.0f) * 0.5f, (p.z + 1.0f) * 0.5f };
            glm::vec3 face_normal = face_normals[i];
            glm::vec2 uv = uv_coords[j];

            vertices.push_back({ p, c, face_normal, uv });
        }

        indices.push_back(vertex_counter + 0);
        indices.push_back(vertex_counter + 1);
        indices.push_back(vertex_counter + 2);

        indices.push_back(vertex_counter + 0);
        indices.push_back(vertex_counter + 2);
        indices.push_back(vertex_counter + 3);

        vertex_counter += POINTS_ON_FACE;
    }
}
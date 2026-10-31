#include "dodecahedron_mesh.hpp"

DodecahedronMesh::DodecahedronMesh() {
    name = "Dodecahedron mesh";
    const float phi{ (1.0f + std::sqrt(5.0f)) / 2.0f };
    std::vector<glm::vec3> points = {
        { -1, -1, -1 },        { -1, -1, 1 },        { -1, 1, -1 },        { -1, 1, 1 },
        { 1, -1, -1 },         { 1, -1, 1 },         { 1, 1, -1 },         { 1, 1, 1 },
        { 0, -1 / phi, -phi }, { 0, -1 / phi, phi }, { 0, 1 / phi, -phi }, { 0, 1 / phi, phi },
        { -1 / phi, -phi, 0 }, { -1 / phi, phi, 0 }, { 1 / phi, -phi, 0 }, { 1 / phi, phi, 0 },
        { -phi, 0, -1 / phi }, { -phi, 0, 1 / phi }, { phi, 0, -1 / phi }, { phi, 0, 1 / phi },
    };
    const float len{ std::sqrt(3.0f) };
    for (auto &p : points) {
        p.x /= len;
        p.y /= len;
        p.z /= len;
    }
    const int FACES_COUNT{ 12 };
    const int POINTS_ON_FACE{ 5 };
    static const int face_indices[FACES_COUNT][POINTS_ON_FACE] = {
        { 16, 2, 10, 8, 0 },  { 0, 12, 1, 17, 16 }, { 0, 8, 4, 14, 12 },  { 13, 15, 6, 10, 2 },
        { 16, 17, 3, 13, 2 }, { 6, 18, 4, 8, 10 },  { 15, 7, 19, 18, 6 }, { 3, 11, 7, 15, 13 },
        { 1, 9, 11, 3, 17 },  { 12, 14, 5, 9, 1 },  { 18, 19, 5, 14, 4 }, { 7, 11, 9, 5, 19 },
    };
    int vertex_counter = 0;
    for (int i = 0; i < FACES_COUNT; ++i) {
        glm::vec3 p0 = points[face_indices[i][0]];
        glm::vec3 p1 = points[face_indices[i][1]];
        glm::vec3 p2 = points[face_indices[i][2]];
        glm::vec3 face_normal = glm::normalize(glm::cross(p1 - p0, p2 - p0));

        float u_coords[POINTS_ON_FACE];
        float v_coords[POINTS_ON_FACE];
        bool has_close_to_zero = false;
        bool has_close_to_one = false;

        for (int j = 0; j < POINTS_ON_FACE; ++j) {
            glm::vec3 p = points[face_indices[i][j]];
            float azimuth = std::atan2(p.z, p.x);
            float polar = std::asin(p.y);

            u_coords[j] = (azimuth + glm::pi<float>()) / (2.0f * glm::pi<float>());
            v_coords[j] = (polar + glm::pi<float>() * 0.5f) / glm::pi<float>();

            if (u_coords[j] < 0.15f)
                has_close_to_zero = true;
            if (u_coords[j] > 0.85f)
                has_close_to_one = true;
        }

        if (has_close_to_zero && has_close_to_one) {
            for (int j = 0; j < POINTS_ON_FACE; ++j) {
                if (u_coords[j] < 0.5f) {
                    u_coords[j] += 1.0f;
                }
            }
        }

        for (int j = 0; j < POINTS_ON_FACE; ++j) {
            glm::vec3 p = points[face_indices[i][j]];
            glm::vec3 c = { (p.x + 1.0f) * 0.5f, (p.y + 1.0f) * 0.5f, (p.z + 1.0f) * 0.5f };
            glm::vec2 uv = { u_coords[j], v_coords[j] };
            vertices.push_back({ p, c, face_normal, uv });
        }

        int start_idx = vertex_counter;

        indices.push_back(start_idx + 0);
        indices.push_back(start_idx + 1);
        indices.push_back(start_idx + 2);

        indices.push_back(start_idx + 0);
        indices.push_back(start_idx + 2);
        indices.push_back(start_idx + 3);

        indices.push_back(start_idx + 0);
        indices.push_back(start_idx + 3);
        indices.push_back(start_idx + 4);

        vertex_counter += POINTS_ON_FACE;
    }
}

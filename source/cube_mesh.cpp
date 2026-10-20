#include "cube_mesh.hpp"

CubeMesh::CubeMesh() {
    name = "Cube mesh";
    std::vector<glm::vec3> points = {
        {-1, -1, -1}, {-1, -1,  1}, {-1,  1, -1}, {-1,  1,  1},
        { 1, -1, -1}, { 1, -1,  1}, { 1,  1, -1}, { 1,  1,  1},
    };
    // const float len{std::sqrt(3.0f)};
    // for (auto& p : points) {
    //     p.x /= len;
    //     p.y /= len;
    //     p.z /= len;
    // }
    const int FACES_COUNT{6};
    const int POINTS_ON_FACE{4};
    static const int face_indices[FACES_COUNT][POINTS_ON_FACE] = {
        {0, 1, 3, 2},
        {4, 6, 7, 5},
        {0, 2, 6, 4},
        {1, 5, 7, 3},
        {0, 4, 5, 1},
        {2, 3, 7, 6},
    };
    for (int i{}; i < points.size(); ++i) {
        glm::vec3 p = points[i];
        glm::vec3 c = { 1.0f, 1.0f, 1.0f };
        vertices.push_back({ p, c, p });
    }
    for (int i{}; i < FACES_COUNT; ++i) {
        indices.push_back(face_indices[i][0]);
        indices.push_back(face_indices[i][1]);
        indices.push_back(face_indices[i][2]);

        indices.push_back(face_indices[i][0]);
        indices.push_back(face_indices[i][2]);
        indices.push_back(face_indices[i][3]);
    }
}
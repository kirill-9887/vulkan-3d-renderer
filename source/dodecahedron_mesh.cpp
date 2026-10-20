#include "dodecahedron_mesh.hpp"

DodecahedronMesh::DodecahedronMesh() {
    name = "Dodecahedron mesh";
    const float phi{(1.0f + std::sqrt(5.0f)) / 2.0f};
    std::vector<glm::vec3> points = {
        {-1, -1, -1}, {-1, -1,  1}, {-1,  1, -1}, {-1,  1,  1},
        { 1, -1, -1}, { 1, -1,  1}, { 1,  1, -1}, { 1,  1,  1},
        {0, -1/phi, -phi}, {0, -1/phi,  phi}, {0,  1/phi, -phi}, {0,  1/phi,  phi},
        {-1/phi, -phi, 0}, {-1/phi,  phi, 0}, { 1/phi, -phi, 0}, { 1/phi,  phi, 0},
        {-phi, 0, -1/phi}, {-phi, 0,  1/phi}, { phi, 0, -1/phi}, { phi, 0,  1/phi}
    };
    const float len{std::sqrt(3.0f)};
    for (auto& p : points) {
        p.x /= len;
        p.y /= len;
        p.z /= len;
    }
    const int FACES_COUNT{12};
    const int POINTS_ON_FACE{5};
    static const int face_indices[FACES_COUNT][POINTS_ON_FACE] = {
        { 16,  2, 10,  8,  0 },
        {  0, 12,  1, 17, 16 },
        {  0,  8,  4, 14, 12 },
        { 13, 15,  6, 10,  2 },
        { 16, 17,  3, 13,  2 },
        {  6, 18,  4,  8, 10 },
        { 15,  7, 19, 18,  6 },
        {  3, 11,  7, 15, 13 },
        {  1,  9, 11,  3, 17 },
        { 12, 14,  5,  9,  1 },
        { 18, 19,  5, 14,  4 },
        {  7, 11,  9,  5, 19 },
    };
    for (int i{}; i < points.size(); ++i) {
        glm::vec3 p = points[i];
        glm::vec3 c = { 
            (points[i].x + 1.0f) * 0.5f,
            (points[i].y + 1.0f) * 0.5f,
            (points[i].z + 1.0f) * 0.5f
        };
        vertices.push_back({ p, c, p });
    }
    for (int i{}; i < FACES_COUNT; ++i) {
        indices.push_back(face_indices[i][0]);
        indices.push_back(face_indices[i][1]);
        indices.push_back(face_indices[i][2]);

        indices.push_back(face_indices[i][0]);
        indices.push_back(face_indices[i][2]);
        indices.push_back(face_indices[i][3]);

        indices.push_back(face_indices[i][0]);
        indices.push_back(face_indices[i][3]);
        indices.push_back(face_indices[i][4]);
    }
}
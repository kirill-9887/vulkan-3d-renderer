#include "sphere_mesh.hpp"
#include "math_utils.hpp"

SphereMesh::SphereMesh(unsigned int sectors, unsigned int stacks) {
    name = "Sphere mesh";

    float x, y, z, xy;
    float sectorStep = 2 * math::PI / sectors;
    float stackStep = math::PI / stacks;
    float sectorAngle, stackAngle;

    for (unsigned int i = 0; i <= stacks; ++i) {
        stackAngle = math::PI / 2 - i * stackStep;
        xy = std::cos(stackAngle);
        z = std::sin(stackAngle);

        for (unsigned int j = 0; j <= sectors; ++j) {
            sectorAngle = j * sectorStep;

            x = xy * std::cos(sectorAngle);
            y = xy * std::sin(sectorAngle);
            
            glm::vec3 p{x, y, z};
            
            glm::vec3 c{
                (x + 1.0f) * 0.5f,
                (y + 1.0f) * 0.5f,
                (z + 1.0f) * 0.5f
            };
            
            glm::vec3 n{x, y, z};

            vertices.push_back({ p, c, n });
        }
    }
    unsigned int k1, k2;
    for (unsigned int i = 0; i < stacks; ++i) {
        k1 = i * (sectors + 1);
        k2 = k1 + sectors + 1;

        for (unsigned int j = 0; j < sectors; ++j, ++k1, ++k2) {
            if (i != 0) {
                indices.push_back(k1);
                indices.push_back(k2);
                indices.push_back(k1 + 1);
            }
            if (i != (stacks - 1)) {
                indices.push_back(k1 + 1);
                indices.push_back(k2);
                indices.push_back(k2 + 1);
            }
        }
    }
}

#include "lab_m1/Tema2/meshes_tema2.h"

#include <vector>
#include <cmath>


Mesh* meshes_tema2::CreateSphere(const std::string &name, float radius, int stacks, int slices,
                                 glm::vec3 color, bool hemisphere)
{
    const float PI = 3.14159265358979f;
    const float thetaMax = hemisphere ? PI / 2.0f : PI;

    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Varfuri la intersectia paralelelor (i) cu meridianele (j)
    for (int i = 0; i <= stacks; i++) {
        float theta = thetaMax * i / stacks;
        for (int j = 0; j <= slices; j++) {
            float phi = 2.0f * PI * j / slices;
            glm::vec3 n(sinf(theta) * cosf(phi), cosf(theta), sinf(theta) * sinf(phi));
            vertices.emplace_back(n * radius, color, n);
        }
    }

    // Fiecare patrulater -> 2 triunghiuri (la poli unul degenereaza, e ok)
    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j < slices; j++) {
            unsigned int a = i * (slices + 1) + j;
            unsigned int b = a + slices + 1;
            indices.insert(indices.end(), { a, a + 1, b });
            indices.insert(indices.end(), { a + 1, b + 1, b });
        }
    }

    // Semisfera: inchidem baza cu un disc (centru + cercul ecuatorial)
    if (hemisphere) {
        unsigned int center = (unsigned int)vertices.size();
        vertices.emplace_back(glm::vec3(0), color, glm::vec3(0, -1, 0));
        unsigned int ring = stacks * (slices + 1);
        for (int j = 0; j < slices; j++) {
            indices.insert(indices.end(), { center, ring + j, ring + j + 1 });
        }
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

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


// Adauga un patrulater a-b-c-d (in ordine trigonometrica privit din exterior) cu normala n
static void AddQuad(std::vector<VertexFormat> &vertices, std::vector<unsigned int> &indices,
                    glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
                    glm::vec3 n, glm::vec3 color)
{
    unsigned int base = (unsigned int)vertices.size();
    vertices.emplace_back(a, color, n);
    vertices.emplace_back(b, color, n);
    vertices.emplace_back(c, color, n);
    vertices.emplace_back(d, color, n);
    indices.insert(indices.end(), { base, base + 1, base + 2, base, base + 2, base + 3 });
}


Mesh* meshes_tema2::CreateBox(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Pentru fiecare fata: normala n si doua axe u, v in planul fetei, cu u x v = n
    const glm::vec3 faces[6][3] = {
        { glm::vec3( 1, 0, 0), glm::vec3(0, 0, -1), glm::vec3(0, 1, 0) },
        { glm::vec3(-1, 0, 0), glm::vec3(0, 0,  1), glm::vec3(0, 1, 0) },
        { glm::vec3( 0, 1, 0), glm::vec3(1, 0,  0), glm::vec3(0, 0, -1) },
        { glm::vec3( 0,-1, 0), glm::vec3(1, 0,  0), glm::vec3(0, 0, 1) },
        { glm::vec3( 0, 0, 1), glm::vec3(1, 0,  0), glm::vec3(0, 1, 0) },
        { glm::vec3( 0, 0,-1), glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0) },
    };

    for (const auto &f : faces) {
        glm::vec3 n = f[0], u = f[1] * 0.5f, v = f[2] * 0.5f, c = n * 0.5f;
        AddQuad(vertices, indices, c - u - v, c + u - v, c + u + v, c - u + v, n, color);
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


Mesh* meshes_tema2::CreateCone(const std::string &name, int slices, glm::vec3 color)
{
    const float PI = 3.14159265358979f;
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Suprafata laterala: pentru raza 1 si inaltime 1, normala e normalize(cos, sin, 1).
    // Varful e duplicat pe fiecare felie ca sa primeasca normala feliei.
    for (int j = 0; j < slices; j++) {
        float phi0 = 2.0f * PI * j / slices;
        float phi1 = 2.0f * PI * (j + 1) / slices;
        float phiM = (phi0 + phi1) / 2.0f;

        glm::vec3 p0(cosf(phi0), sinf(phi0), 0);
        glm::vec3 p1(cosf(phi1), sinf(phi1), 0);
        glm::vec3 n0 = glm::normalize(glm::vec3(cosf(phi0), sinf(phi0), 1));
        glm::vec3 n1 = glm::normalize(glm::vec3(cosf(phi1), sinf(phi1), 1));
        glm::vec3 nM = glm::normalize(glm::vec3(cosf(phiM), sinf(phiM), 1));

        unsigned int base = (unsigned int)vertices.size();
        vertices.emplace_back(p0, color, n0);
        vertices.emplace_back(p1, color, n1);
        vertices.emplace_back(glm::vec3(0, 0, 1), color, nM);
        indices.insert(indices.end(), { base, base + 1, base + 2 });
    }

    // Discul bazei, cu normala spre -z
    unsigned int center = (unsigned int)vertices.size();
    vertices.emplace_back(glm::vec3(0), color, glm::vec3(0, 0, -1));
    for (int j = 0; j <= slices; j++) {
        float phi = 2.0f * PI * j / slices;
        vertices.emplace_back(glm::vec3(cosf(phi), sinf(phi), 0), color, glm::vec3(0, 0, -1));
    }
    for (int j = 0; j < slices; j++) {
        unsigned int a = center + 1 + j;
        indices.insert(indices.end(), { center, a + 1, a });
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


Mesh* meshes_tema2::CreateTriangularPrism(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Triunghiul de baza, in ordine trigonometrica in XY
    const glm::vec2 tri[3] = { glm::vec2(-0.5f, -0.5f), glm::vec2(0.5f, -0.5f), glm::vec2(0.0f, 0.5f) };

    // Capace: fata (+z) si spate (-z)
    unsigned int base = (unsigned int)vertices.size();
    for (int i = 0; i < 3; i++)
        vertices.emplace_back(glm::vec3(tri[i], 0.5f), color, glm::vec3(0, 0, 1));
    indices.insert(indices.end(), { base, base + 1, base + 2 });

    base = (unsigned int)vertices.size();
    for (int i = 0; i < 3; i++)
        vertices.emplace_back(glm::vec3(tri[i], -0.5f), color, glm::vec3(0, 0, -1));
    indices.insert(indices.end(), { base, base + 2, base + 1 });

    // 3 fete laterale; pentru muchia P -> Q normala exterioara e (dy, -dx)
    for (int i = 0; i < 3; i++) {
        glm::vec2 P = tri[i], Q = tri[(i + 1) % 3];
        glm::vec2 d = Q - P;
        glm::vec3 n = glm::normalize(glm::vec3(d.y, -d.x, 0));
        AddQuad(vertices, indices,
                glm::vec3(P, -0.5f), glm::vec3(Q, -0.5f), glm::vec3(Q, 0.5f), glm::vec3(P, 0.5f),
                n, color);
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


Mesh* meshes_tema2::CreateRect(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    AddQuad(vertices, indices,
            glm::vec3(0, 0, 0), glm::vec3(1, 0, 0), glm::vec3(1, 1, 0), glm::vec3(0, 1, 0),
            glm::vec3(0, 0, 1), color);

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

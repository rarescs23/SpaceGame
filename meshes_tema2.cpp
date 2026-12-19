#include "lab_m1/Tema2/meshes_tema2.h"

#include <vector>
#include <cmath>

// Cum se construieste un mesh:
//   vertices = lista de varfuri (pozitie, culoare, normala)
//   indices  = lista de triunghiuri; fiecare triunghi = 3 numere, adica pozitiile
//              celor 3 varfuri in lista vertices
// Indicele unui varf = vertices.size() chiar inainte sa il adaugam.


// Etapa 1: primitive generate in cod
Mesh* meshes_tema2::CreateSphere(const std::string &name, float radius, int stacks, int slices,
                                 glm::vec3 color, bool hemisphere)
{
    const float PI = 3.14159265358979f;
    const float thetaMax = hemisphere ? PI / 2.0f : PI;

    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Varfurile: o grila de (stacks + 1) paralele x (slices + 1) meridiane.
    // theta = unghiul de la polul nord in jos, phi = unghiul in jurul axei OY.
    for (int i = 0; i <= stacks; i++) {
        float theta = thetaMax * i / stacks;
        for (int j = 0; j <= slices; j++) {
            float phi = 2.0f * PI * j / slices;

            // Pe o sfera centrata in origine, normala are aceeasi directie ca pozitia
            glm::vec3 normal(sinf(theta) * cosf(phi), cosf(theta), sinf(theta) * sinf(phi));
            vertices.push_back(VertexFormat(normal * radius, color, normal));
        }
    }

    // Triunghiurile: fiecare "patratel" al grilei devine 2 triunghiuri.
    // Un rand al grilei are (slices + 1) varfuri, deci varful (i, j) e la indicele
    // i * (slices + 1) + j, iar varful de dedesubt e cu (slices + 1) mai departe.
    for (int i = 0; i < stacks; i++) {
        for (int j = 0; j < slices; j++) {
            unsigned int indexCurrent    = i * (slices + 1) + j;
            unsigned int indexRight      = indexCurrent + 1;
            unsigned int indexBelow      = indexCurrent + (slices + 1);
            unsigned int indexBelowRight = indexBelow + 1;

            // Primul triunghi al patratelului
            indices.push_back(indexCurrent);
            indices.push_back(indexRight);
            indices.push_back(indexBelow);

            // Al doilea triunghi al patratelului
            indices.push_back(indexRight);
            indices.push_back(indexBelowRight);
            indices.push_back(indexBelow);
        }
    }

    // Semisfera: inchidem baza cu un disc (centrul + varfurile de pe ecuator)
    if (hemisphere) {
        unsigned int indexCenter = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(0, 0, 0), color, glm::vec3(0, -1, 0)));

        // Ecuatorul e ultimul rand al grilei (i = stacks)
        unsigned int indexEquatorStart = stacks * (slices + 1);
        for (int j = 0; j < slices; j++) {
            indices.push_back(indexCenter);
            indices.push_back(indexEquatorStart + j);
            indices.push_back(indexEquatorStart + j + 1);
        }
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


// Etapa 1: primitive generate in cod
// Adauga un patrulater a-b-c-d (in ordine trigonometrica privit din exterior),
// cu aceeasi normala n in toate cele 4 colturi, ca 2 triunghiuri: a-b-c si a-c-d.
static void AddQuad(std::vector<VertexFormat> &vertices, std::vector<unsigned int> &indices,
                    glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
                    glm::vec3 n, glm::vec3 color)
{
    unsigned int indexA = vertices.size();
    vertices.push_back(VertexFormat(a, color, n));

    unsigned int indexB = vertices.size();
    vertices.push_back(VertexFormat(b, color, n));

    unsigned int indexC = vertices.size();
    vertices.push_back(VertexFormat(c, color, n));

    unsigned int indexD = vertices.size();
    vertices.push_back(VertexFormat(d, color, n));

    // Triunghiul a-b-c
    indices.push_back(indexA);
    indices.push_back(indexB);
    indices.push_back(indexC);

    // Triunghiul a-c-d
    indices.push_back(indexA);
    indices.push_back(indexC);
    indices.push_back(indexD);
}


// Etapa 1: primitive generate in cod
Mesh* meshes_tema2::CreateBox(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Cub unitate centrat in origine: coordonatele merg de la -h la +h.
    // Fiecare fata are propriile 4 varfuri (in total 24), ca sa aiba normala ei.
    const float h = 0.5f;

    // Fata dreapta (+x)
    AddQuad(vertices, indices,
            glm::vec3(h, -h,  h), glm::vec3(h, -h, -h), glm::vec3(h,  h, -h), glm::vec3(h,  h,  h),
            glm::vec3(1, 0, 0), color);

    // Fata stanga (-x)
    AddQuad(vertices, indices,
            glm::vec3(-h, -h, -h), glm::vec3(-h, -h,  h), glm::vec3(-h,  h,  h), glm::vec3(-h,  h, -h),
            glm::vec3(-1, 0, 0), color);

    // Fata de sus (+y)
    AddQuad(vertices, indices,
            glm::vec3(-h, h,  h), glm::vec3( h, h,  h), glm::vec3( h, h, -h), glm::vec3(-h, h, -h),
            glm::vec3(0, 1, 0), color);

    // Fata de jos (-y)
    AddQuad(vertices, indices,
            glm::vec3(-h, -h, -h), glm::vec3( h, -h, -h), glm::vec3( h, -h,  h), glm::vec3(-h, -h,  h),
            glm::vec3(0, -1, 0), color);

    // Fata din fata (+z)
    AddQuad(vertices, indices,
            glm::vec3(-h, -h, h), glm::vec3( h, -h, h), glm::vec3( h,  h, h), glm::vec3(-h,  h, h),
            glm::vec3(0, 0, 1), color);

    // Fata din spate (-z)
    AddQuad(vertices, indices,
            glm::vec3( h, -h, -h), glm::vec3(-h, -h, -h), glm::vec3(-h,  h, -h), glm::vec3( h,  h, -h),
            glm::vec3(0, 0, -1), color);

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


// Etapa 1: primitive generate in cod
Mesh* meshes_tema2::CreateCone(const std::string &name, int slices, glm::vec3 color)
{
    const float PI = 3.14159265358979f;
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Suprafata laterala: cercul bazei (raza 1, z = 0) e impartit in `slices` felii.
    // Fiecare felie = un triunghi: 2 puncte vecine de pe cerc (p0, p1) + varful (0, 0, 1).
    // Normala peretelui inclinat: normalize(cos, sin, 1) (spre exterior si spre varf).
    for (int j = 0; j < slices; j++) {
        float phi0 = 2.0f * PI * j / slices;        // inceputul feliei
        float phi1 = 2.0f * PI * (j + 1) / slices;  // sfarsitul feliei
        float phiM = (phi0 + phi1) / 2.0f;          // mijlocul feliei

        glm::vec3 p0(cosf(phi0), sinf(phi0), 0);
        glm::vec3 p1(cosf(phi1), sinf(phi1), 0);
        glm::vec3 apex(0, 0, 1);

        glm::vec3 n0 = glm::normalize(glm::vec3(cosf(phi0), sinf(phi0), 1));
        glm::vec3 n1 = glm::normalize(glm::vec3(cosf(phi1), sinf(phi1), 1));
        glm::vec3 nM = glm::normalize(glm::vec3(cosf(phiM), sinf(phiM), 1));

        unsigned int indexP0 = vertices.size();
        vertices.push_back(VertexFormat(p0, color, n0));

        unsigned int indexP1 = vertices.size();
        vertices.push_back(VertexFormat(p1, color, n1));

        // Varful e adaugat din nou la fiecare felie, ca sa primeasca normala feliei
        unsigned int indexApex = vertices.size();
        vertices.push_back(VertexFormat(apex, color, nM));

        indices.push_back(indexP0);
        indices.push_back(indexP1);
        indices.push_back(indexApex);
    }

    // Discul bazei: centrul + punctele de pe cerc, toate cu normala spre -z.
    // Punctele de pe cerc sunt adaugate separat de cele ale peretelui lateral,
    // pentru ca aici au alta normala.
    glm::vec3 baseNormal(0, 0, -1);

    unsigned int indexCenter = vertices.size();
    vertices.push_back(VertexFormat(glm::vec3(0, 0, 0), color, baseNormal));

    // slices + 1 puncte: ultimul (phi = 2*PI) e acelasi cu primul, ca discul sa se inchida
    unsigned int indexCircleStart = vertices.size();
    for (int j = 0; j <= slices; j++) {
        float phi = 2.0f * PI * j / slices;
        vertices.push_back(VertexFormat(glm::vec3(cosf(phi), sinf(phi), 0), color, baseNormal));
    }

    // Fiecare felie a discului = centrul + 2 puncte vecine de pe cerc
    for (int j = 0; j < slices; j++) {
        unsigned int indexCurrent = indexCircleStart + j;
        unsigned int indexNext = indexCurrent + 1;

        indices.push_back(indexCenter);
        indices.push_back(indexNext);
        indices.push_back(indexCurrent);
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


// Etapa 1: primitive generate in cod
Mesh* meshes_tema2::CreateTriangularPrism(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Triunghiul de baza, in planul XY: A stanga-jos, B dreapta-jos, C sus.
    // Prisma = triunghiul extrudat pe Z, intre z = -0.5 (spate) si z = +0.5 (fata).
    const float h = 0.5f;
    glm::vec2 A(-0.5f, -0.5f);
    glm::vec2 B( 0.5f, -0.5f);
    glm::vec2 C( 0.0f,  0.5f);

    // Capacul din fata (z = +h), normala +z
    {
        glm::vec3 normal(0, 0, 1);

        unsigned int indexA = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(A, h), color, normal));

        unsigned int indexB = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(B, h), color, normal));

        unsigned int indexC = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(C, h), color, normal));

        indices.push_back(indexA);
        indices.push_back(indexB);
        indices.push_back(indexC);
    }

    // Capacul din spate (z = -h), normala -z; ordinea A-C-B, ca sa fie
    // tot trigonometrica privit din exterior (din spate)
    {
        glm::vec3 normal(0, 0, -1);

        unsigned int indexA = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(A, -h), color, normal));

        unsigned int indexB = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(B, -h), color, normal));

        unsigned int indexC = vertices.size();
        vertices.push_back(VertexFormat(glm::vec3(C, -h), color, normal));

        indices.push_back(indexA);
        indices.push_back(indexC);
        indices.push_back(indexB);
    }

    // Cele 3 fete laterale, cate una pe fiecare latura a triunghiului.
    // Pentru latura P -> Q (parcursa trigonometric), normala spre exterior e (dy, -dx, 0).
    glm::vec2 edges[3][2] = { { A, B }, { B, C }, { C, A } };
    for (int i = 0; i < 3; i++) {
        glm::vec2 P = edges[i][0];
        glm::vec2 Q = edges[i][1];
        glm::vec2 d = Q - P;
        glm::vec3 normal = glm::normalize(glm::vec3(d.y, -d.x, 0));

        AddQuad(vertices, indices,
                glm::vec3(P, -h), glm::vec3(Q, -h), glm::vec3(Q, h), glm::vec3(P, h),
                normal, color);
    }

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


// Etapa 1: primitive generate in cod (folosit la bara de durabilitate, Etapa 8)
Mesh* meshes_tema2::CreateRect(const std::string &name, glm::vec3 color)
{
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Dreptunghi [0,1] x [0,1] in planul z = 0, cu coltul stanga-jos in origine
    AddQuad(vertices, indices,
            glm::vec3(0, 0, 0), glm::vec3(1, 0, 0), glm::vec3(1, 1, 0), glm::vec3(0, 1, 0),
            glm::vec3(0, 0, 1), color);

    Mesh *mesh = new Mesh(name);
    mesh->InitFromData(vertices, indices);
    return mesh;
}


// A8: inel planetar generat procedural (banda intre doua cercuri concentrice)
Mesh* meshes_tema2::CreateRing(const std::string &name, float innerRadius, float outerRadius,
                               int slices, glm::vec3 color)
{
    const float PI = 3.14159265358979f;
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    // Inelul e plat, in planul XZ, deci normala e aceeasi peste tot: in sus
    glm::vec3 normal(0, 1, 0);

    // j merge pana la slices inclusiv: ultima pereche (phi = 2*PI) e aceeasi cu prima,
    // ca banda sa se inchida
    for (int j = 0; j <= slices; j++) {
        float phi = 2.0f * PI * j / slices;
        glm::vec3 direction(cosf(phi), 0, sinf(phi));

        unsigned int indexOuter = vertices.size();
        vertices.push_back(VertexFormat(direction * outerRadius, color, normal));
        indices.push_back(indexOuter);

        unsigned int indexInner = vertices.size();
        vertices.push_back(VertexFormat(direction * innerRadius, color, normal));
        indices.push_back(indexInner);
    }

    // GL_TRIANGLE_STRIP: fiecare varf nou formeaza un triunghi cu cele doua dinaintea lui
    // (exterior0, interior0, exterior1), (interior0, exterior1, interior1), ...
    Mesh *mesh = new Mesh(name);
    mesh->SetDrawMode(GL_TRIANGLE_STRIP);
    mesh->InitFromData(vertices, indices);
    return mesh;
}

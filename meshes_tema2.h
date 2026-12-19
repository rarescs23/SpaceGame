#pragma once

#include <string>

#include "core/gpu/mesh.h"
#include "utils/glm_utils.h"


// Etapa 1: primitive generate in cod (sfera, semisfera, cub, con, prisma, dreptunghi)
namespace meshes_tema2
{
    // Sfera "glob": paralele x meridiane, coordonate sferice
    //   x = r*sin(theta)*cos(phi), y = r*cos(theta), z = r*sin(theta)*sin(phi)
    // hemisphere = true -> theta in [0, pi/2] (cockpit)
    Mesh* CreateSphere(const std::string &name, float radius, int stacks, int slices,
                       glm::vec3 color, bool hemisphere = false);

    // Paralelipiped unitate centrat in origine, [-0.5, 0.5]^3.
    // 24 de varfuri (4 pe fata) ca fiecare fata sa aiba normala ei.
    Mesh* CreateBox(const std::string &name, glm::vec3 color);

    // Con: baza = cerc de raza 1 in planul z = 0, varful in (0, 0, 1).
    // Include si discul bazei.
    Mesh* CreateCone(const std::string &name, int slices, glm::vec3 color);

    // Prisma triunghiulara: triunghiul (-0.5,-0.5) (0.5,-0.5) (0,0.5) in XY,
    // extrudat pe Z intre -0.5 si 0.5. 2 capace + 3 fete dreptunghiulare.
    Mesh* CreateTriangularPrism(const std::string &name, glm::vec3 color);

    // Dreptunghi in [0,1] x [0,1] (planul z = 0), ancorat in coltul stanga-jos:
    // scalat pe X se scurteaza din dreapta (bara de durabilitate).
    Mesh* CreateRect(const std::string &name, glm::vec3 color);

    // A8: inel plat in planul XZ (y = 0), intre raza interioara si cea exterioara.
    // Pentru fiecare unghi: un varf exterior + unul interior; prima pereche se repeta
    // la final; desenat cu GL_TRIANGLE_STRIP.
    Mesh* CreateRing(const std::string &name, float innerRadius, float outerRadius,
                     int slices, glm::vec3 color);
}

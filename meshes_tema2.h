#pragma once

#include <string>

#include "core/gpu/mesh.h"
#include "utils/glm_utils.h"


namespace meshes_tema2
{
    // Sfera "glob": paralele x meridiane, coordonate sferice
    //   x = r*sin(theta)*cos(phi), y = r*cos(theta), z = r*sin(theta)*sin(phi)
    // hemisphere = true -> theta in [0, pi/2] (cockpit)
    Mesh* CreateSphere(const std::string &name, float radius, int stacks, int slices,
                       glm::vec3 color, bool hemisphere = false);

    // TODO (Etapa 3): primitivele navei
    // Mesh* CreateBox(const std::string &name, glm::vec3 color);
    // Mesh* CreateCone(const std::string &name, int slices, glm::vec3 color);
    // Mesh* CreateTriangularPrism(const std::string &name, glm::vec3 color);

    // TODO (Etapa 8): dreptunghi 2D pentru bara de durabilitate
    // Mesh* CreateRect(const std::string &name, glm::vec3 color);
}

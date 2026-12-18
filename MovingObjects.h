#pragma once

#include "utils/glm_utils.h"


namespace tema2
{
    // Etapa 6: asteroid - zboara in linie dreapta cu viteza constanta, se intoarce la marginile hartii
    struct Asteroid
    {
        glm::vec3 pos;          // centrul (si centrul sferei de coliziune)
        glm::vec3 velocity;     // directia * viteza, in unitati / secunda
        float radius;           // raza sferei (si raza de coliziune)
        glm::vec3 color;
    };

    // Etapa 6: nava autonoma - ca asteroidul, dar zboara la inaltime constanta (velocity.y = 0)
    // si e desenata cu modelul navei, rotita in directia de zbor
    struct AutoShip
    {
        glm::vec3 pos;
        glm::vec3 velocity;
    };
}   // namespace tema2

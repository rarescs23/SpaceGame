#pragma once

#include "utils/glm_utils.h"


namespace tema2
{
    // Etapa 2: Soare, planeta sau satelit. Toate orbitele sunt cercuri in planul XOZ,
    // in jurul corpului parinte (Soarele sta fix in origine, fara parinte).
    struct CelestialBody
    {
        float radius;           // raza sferei (folosita si la coliziuni)
        glm::vec3 color;
        float orbitRadius;      // distanta fata de parinte
        float orbitSpeed;       // rad/s pe orbita
        float angle;            // unghiul curent pe orbita
        float spinSpeed;        // rad/s in jurul propriei axe OY
        float spin;             // unghiul curent de rotatie proprie
        int parent;             // indexul parintelui in vector, -1 = fara parinte
        bool emissive;          // Soarele: culoare plina, fara iluminare
    };
}   // namespace tema2

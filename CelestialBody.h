#pragma once

#include <vector>
#include <cmath>

#include "utils/glm_utils.h"


namespace tema2
{
    // Soare, planeta sau satelit. Toate orbitele sunt cercuri in planul XOZ,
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


    // Pozitia curenta in lume: pozitia parintelui + punctul de pe orbita.
    // Acelasi sens ca glm::rotate(angle, OY) aplicat lui (orbitRadius, 0, 0).
    inline glm::vec3 WorldPos(const std::vector<CelestialBody> &bodies, int index)
    {
        const CelestialBody &b = bodies[index];
        glm::vec3 offset(b.orbitRadius * cosf(b.angle), 0, -b.orbitRadius * sinf(b.angle));
        if (b.parent < 0)
            return offset;
        return WorldPos(bodies, b.parent) + offset;
    }
}   // namespace tema2

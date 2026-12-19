#pragma once

#include "utils/glm_utils.h"


namespace tema2
{
    // Asteroid - zboara in linie dreapta cu viteza constanta, se intoarce la marginile hartii
    struct Asteroid
    {
        glm::vec3 pos;          // centrul (si centrul sferei de coliziune)
        glm::vec3 velocity;     // directia * viteza, in unitati / secunda
        float radius;           // raza sferei (si raza de coliziune)
        glm::vec3 color;

        // ID fix (nu se schimba cand alti asteroizi sunt eliminati din vector)
        int id;
        // Lovit de proiectil -> animatia de disparitie (nu mai participa la coliziuni)
        bool dying;
        float dyingTime;        // secunde de la lovitura
    };

    // Nava autonoma - ca asteroidul, dar zboara la inaltime constanta (velocity.y = 0)
    // si e desenata cu modelul navei, rotita in directia de zbor
    struct AutoShip
    {
        glm::vec3 pos;
        glm::vec3 velocity;

        // La fel ca la asteroid
        int id;
        bool dying;
        float dyingTime;
    };

    // Proiectil - zboara rectiliniu pe directia navei de la lansare
    struct Projectile
    {
        glm::vec3 pos;
        glm::vec3 direction;    // fixata la lansare, lungime 1
        float traveled;         // distanta parcursa (dispare la distanta maxima)
    };

    // Fragment desprins dintr-un asteroid distrus (doar vizual, fara coliziuni)
    struct Particle
    {
        glm::vec3 pos;
        glm::vec3 velocity;     // directie aleatoare * viteza
        glm::vec3 color;
        float size;             // latura cubului la nastere
        float life;             // secunde ramase
        float maxLife;          // durata totala (pentru micsorare: size * life / maxLife)
    };
}   // namespace tema2

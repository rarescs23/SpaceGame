#pragma once

#include "components/simple_scene.h"
#include "lab_m1/Tema2/camera_tema2.h"
#include "lab_m1/Tema2/CelestialBody.h"
#include "lab_m1/Tema2/MovingObjects.h"

#include <vector>
#include <set>


namespace m1
{
    class Tema2 : public gfxc::SimpleScene
    {
     public:
        Tema2();
        ~Tema2();

        // Etapa 0: scena (initializare, cadru, desenare, input)
        void Init() override;

     private:
        void FrameStart() override;
        void Update(float deltaTimeSeconds) override;
        void FrameEnd() override;

        void RenderColored(Mesh *mesh, const glm::mat4 &modelMatrix,
                           const glm::vec3 &color, bool emissive = false);

        void OnInputUpdate(float deltaTime, int mods) override;
        void OnKeyPress(int key, int mods) override;
        void OnKeyRelease(int key, int mods) override;
        void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
        void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods) override;
        void OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY) override;
        void OnWindowResize(int width, int height) override;

     protected:
        // Etapa 0: camera proprie (Lab 5) si proiectia
        tema2::Camera *camera;
        glm::mat4 projectionMatrix;

        // Etapa 2: sistemul solar (indexul 0 = Soarele, apoi planete si sateliti)
        void InitSolarSystem();
        int AddBody(float radius, glm::vec3 color, float orbitRadius, float orbitSpeed,
                    float startAngle, float spinSpeed, int parent, bool emissive = false);
        std::vector<tema2::CelestialBody> bodies;
        // Etapa 2: pozitia curenta in lume a corpului bodies[index] (refolosita la coliziuni)
        glm::vec3 WorldPos(int index) const;

        // A8: inel pe planeta 2 (in bodies: 0 = Soarele, 1 = planeta 1, 2 = satelitul ei, 3 = planeta 2)
        static constexpr int RING_BODY_INDEX = 3;
        // Raze alese intre raza planetei (2.5) si cel mai apropiat punct al satelitului ei
        // (orbita 4.5 - raza 0.6 = 3.9), ca satelitul sa nu treaca prin inel
        static constexpr float RING_INNER = 3.0f;
        static constexpr float RING_OUTER = 3.8f;
        static constexpr float RING_TILT = 0.35f;       // inclinare pe OX (radiani), doar estetic

        // Etapa 3: nava (botul pe +z); fiecare piesa = shipMatrix * matricea ei locala
        void RenderShip(const glm::mat4 &shipMatrix);
        // Etapa 3: raza sferei de coliziune a navei: cel mai departat punct e varful aripii,
        // la (2.0, 0, -0.2) -> distanta ~2.01 fata de centru
        static constexpr float SHIP_RADIUS = 2.1f;

        // Etapa 4: starea navei jucatorului
        glm::vec3 shipPos;      // pozitia centrului navei in lume
        float shipYaw;          // unghiul de rotatie pe OY (0 = botul spre +z)

        static constexpr float SHIP_SPEED = 20.0f;  // unitati / secunda (A4: viteza maxima)
        static constexpr float SHIP_ROT_SPEED = 2.0f;  // radiani / secunda (~115 grade/s)

        // A4: inertie - viteza navei se pastreaza intre cadre
        glm::vec3 shipVelocity;                         // unitati / secunda
        static constexpr float SHIP_THRUST = 25.0f;     // acceleratia propulsoarelor (unitati / s^2)
        static constexpr float SHIP_BRAKE = 30.0f;      // cat scade modulul vitezei pe secunda la frana
        static constexpr float SHIP_RESTITUTION = 0.5f; // A4: cat din viteza pe normala se pastreaza la impact
        // A4: la contactul navei cu un obstacol, viteza spre obstacol e reflectata (nava ricoseaza)
        void BounceShip(const glm::vec3 &normal);

        // Etapa 4: directia in care priveste nava (din yaw): botul e pe +z la yaw = 0
        glm::vec3 ShipForward() const;

        // Etapa 5: camera third-person (in spatele si deasupra navei)
        void UpdateFollowCamera();
        static constexpr float CAMERA_BACK = 10.0f;    // cat de in spate sta camera
        static constexpr float CAMERA_UP = 4.0f;       // cat de sus sta camera
        static constexpr float CAMERA_AHEAD = 6.0f;    // cat de in fata navei priveste

        // Etapa 5: true = camera libera de debug (C comuta); false = camera urmareste nava
        bool freeCamera;

        // Etapa 6: limitele hartii (de la -MAP_LIMIT la +MAP_LIMIT pe fiecare axa)
        static constexpr float MAP_LIMIT = 100.0f;

        // Etapa 6: numar aleator in [min, max]
        float RandomFloat(float min, float max);
        // Etapa 6: pozitie aleatoare in harta care nu atinge Soarele, planetele, satelitii sau nava
        glm::vec3 RandomFreePosition(float radius);

        // Etapa 6: asteroizi
        void InitAsteroids();
        std::vector<tema2::Asteroid> asteroids;
        static constexpr int ASTEROID_COUNT = 12;

        // Etapa 6: intoarce obiectul spre interior cand sfera lui iese din harta pe o axa
        void BounceInsideMap(glm::vec3 &pos, glm::vec3 &velocity, float radius);

        // Etapa 6: nave autonome (zboara la inaltime constanta, orientate pe directia de zbor)
        void InitAutoShips();
        std::vector<tema2::AutoShip> autoShips;
        static constexpr int AUTO_SHIP_COUNT = 3;

        // Etapa 7: coliziuni sfera - sfera
        // true daca sferele (pA, rA) si (pB, rB) se ating: distanta <= suma razelor
        bool SpheresTouch(const glm::vec3 &pA, float rA, const glm::vec3 &pB, float rB) const;
        // Directia de la B spre A, de lungime 1 (in ce sens impingem A)
        glm::vec3 ContactNormal(const glm::vec3 &pA, const glm::vec3 &pB) const;
        // Separare cand doar A se misca (B e fix: corp ceresc sau nava autonoma)
        void PushOut(glm::vec3 &pA, float rA, const glm::vec3 &pB, float rB);
        // Separare cand ambele se misca: fiecare cate jumatate, in sensuri opuse
        void PushApart(glm::vec3 &pA, float rA, glm::vec3 &pB, float rB);
        // Verifica toate perechile cerute si separa obiectele care se suprapun
        void HandleCollisions();

        // Etapa 8: durabilitatea navei
        float hp;
        static constexpr float MAX_HP = 100.0f;
        static constexpr float DAMAGE_SHIP = 5.0f;       // contact cu o nava autonoma
        static constexpr float DAMAGE_ASTEROID = 10.0f;
        static constexpr float DAMAGE_BODY = 15.0f;      // planeta sau satelit
        static constexpr float DAMAGE_SUN = 20.0f;

        // Etapa 8: ID-uri unice pentru obiectele pe care le poate atinge nava
        static constexpr int ID_ASTEROID_BASE = 1000;    // asteroidul i  -> 1000 + i
        static constexpr int ID_AUTOSHIP_BASE = 2000;    // nava autonoma i -> 2000 + i
        // Toleranta pentru "inca se ating" (evita pierderi repetate din erori de rotunjire)
        static constexpr float CONTACT_MARGIN = 0.1f;

        // Etapa 8: obiectele atinse de nava in cadrul curent si in cel anterior
        std::set<int> touchingNow;
        std::set<int> touchingPrev;
        // Noteaza contactul cu obiectul `id`; scade durabilitatea doar la inceputul contactului
        void RegisterHit(int id, float damage);

        // Etapa 8: desenare cu matrici date (pentru HUD: view identitate + proiectie ortografica)
        void DrawMesh(Mesh *mesh, const glm::mat4 &modelMatrix, const glm::mat4 &viewMatrix,
                      const glm::mat4 &projection, const glm::vec3 &color, bool emissive);
        // Etapa 8: bara de durabilitate, desenata peste scena
        void RenderHUD();

        // Etapa 9: nava jucatorului exista? (false = distrusa, mod spectator)
        bool shipAlive;

        // Etapa 9: proiectile
        std::vector<tema2::Projectile> projectiles;
        static constexpr float PROJECTILE_SPEED = 60.0f;      // unitati / secunda
        static constexpr float PROJECTILE_MAX_DIST = 150.0f;  // dupa atat dispare
        static constexpr float PROJECTILE_RADIUS = 0.3f;
        // Lanseaza un proiectil din fata navei, pe directia ei curenta
        void FireProjectile();
        // Misca proiectilele si trateaza primul impact / distanta maxima
        void UpdateProjectiles(float deltaTime);

        // Etapa 9: animatia de disparitie (micsorare de la 1 la 0)
        static constexpr float DYING_DURATION = 0.5f;
        // Avanseaza animatiile si elimina obiectele care au disparut complet
        void UpdateDying(float deltaTime);

        // Etapa 9: R in modul spectator - scena noua, nava noua intr-un loc liber, hp = 100
        void ResetGame();

        // A7: fundal sferic cu gradient, centrat in camera
        static constexpr float SKY_RADIUS = 400.0f;     // sub planul indepartat (500)
        void RenderSky();

        // A6: particule la distrugerea asteroizilor
        std::vector<tema2::Particle> particles;
        static constexpr int PARTICLE_COUNT = 16;       // cel putin 10, cere enuntul
        // Creeaza fragmentele in jurul punctului de impact, in culoarea asteroidului
        void SpawnParticles(const glm::vec3 &impactPoint, const glm::vec3 &color);
        // Misca fragmentele, le scade viata si le sterge pe cele expirate
        void UpdateParticles(float deltaTime);
    };
}   // namespace m1

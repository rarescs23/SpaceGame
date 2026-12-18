#pragma once

#include "components/simple_scene.h"
#include "lab_m1/Tema2/camera_tema2.h"
#include "lab_m1/Tema2/CelestialBody.h"

#include <vector>


namespace m1
{
    class Tema2 : public gfxc::SimpleScene
    {
     public:
        Tema2();
        ~Tema2();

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
        tema2::Camera *camera;
        glm::mat4 projectionMatrix;

        // Etapa 2: sistemul solar (indexul 0 = Soarele, apoi planete si sateliti)
        void InitSolarSystem();
        int AddBody(float radius, glm::vec3 color, float orbitRadius, float orbitSpeed,
                    float startAngle, float spinSpeed, int parent, bool emissive = false);
        std::vector<tema2::CelestialBody> bodies;
        // Pozitia curenta in lume a corpului bodies[index] (refolosita la coliziuni)
        glm::vec3 WorldPos(int index) const;

        // Etapa 3: nava (botul pe +z); fiecare piesa = shipMatrix * matricea ei locala
        void RenderShip(const glm::mat4 &shipMatrix);
        // Raza sferei de coliziune a navei: cel mai departat punct e varful aripii,
        // la (2.0, 0, -0.2) -> distanta ~2.01 fata de centru
        static constexpr float SHIP_RADIUS = 2.1f;

        // Etapa 4: starea navei jucatorului
        glm::vec3 shipPos;      // pozitia centrului navei in lume
        float shipYaw;          // unghiul de rotatie pe OY (0 = botul spre +z)

        static constexpr float SHIP_SPEED = 20.0f;  // unitati / secunda
        static constexpr float SHIP_ROT_SPEED = 2.0f;  // radiani / secunda (~115 grade/s)

        // Directia in care priveste nava (din yaw): botul e pe +z la yaw = 0
        glm::vec3 ShipForward() const;

        // Etapa 5: camera third-person (in spatele si deasupra navei)
        void UpdateFollowCamera();
        static constexpr float CAMERA_BACK = 10.0f;    // cat de in spate sta camera
        static constexpr float CAMERA_UP = 4.0f;       // cat de sus sta camera
        static constexpr float CAMERA_AHEAD = 6.0f;    // cat de in fata navei priveste

        // true = camera libera de debug (C comuta); false = camera urmareste nava
        bool freeCamera;
    };
}   // namespace m1

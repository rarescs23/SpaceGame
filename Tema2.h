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

        // Etapa 1: rotatia randului de primitive de test
        float primitiveTestAngle;
    };
}   // namespace m1

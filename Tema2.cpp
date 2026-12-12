#include "lab_m1/Tema2/Tema2.h"
#include "lab_m1/Tema2/meshes_tema2.h"

#include <vector>
#include <string>
#include <iostream>

using namespace std;
using namespace m1;


Tema2::Tema2()
{
}


Tema2::~Tema2()
{
    delete camera;
}


void Tema2::Init()
{
    // Camera proprie (din Lab 5); in Etapa 5 devine third-person dupa nava
    camera = new tema2::Camera();
    camera->Set(glm::vec3(0, 25, 60), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    camera->distanceToTarget = glm::length(glm::vec3(0, 25, 60));

    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 0.1f, 500.0f);

    // Shader propriu: culoare uniforma + difuz de la Soare
    {
        Shader *shader = new Shader("Tema2Shader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // Mesh-uri generate in cod (culoarea reala vine din uniforma object_color)
    {
        Mesh *m = meshes_tema2::CreateSphere("sphere", 1.0f, 32, 48, glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }
    {
        Mesh *m = meshes_tema2::CreateSphere("hemisphere", 1.0f, 16, 48, glm::vec3(1), true);
        meshes[m->GetMeshID()] = m;
    }
    {
        Mesh *m = meshes_tema2::CreateBox("box", glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }
    {
        Mesh *m = meshes_tema2::CreateCone("cone", 32, glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }
    {
        Mesh *m = meshes_tema2::CreateTriangularPrism("prism", glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }
    {
        Mesh *m = meshes_tema2::CreateRect("rect", glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }

    primitiveTestAngle = 0;

    sunAngle = 0;
    planetOrbitAngle = 0;
}


void Tema2::FrameStart()
{
    glClearColor(0.01f, 0.01f, 0.04f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Pe Retina (macOS) rezolutia e deja in pixeli de framebuffer
    glm::ivec2 resolution = window->GetResolution(true);
    glViewport(0, 0, resolution.x, resolution.y);
}


void Tema2::Update(float deltaTimeSeconds)
{
    sunAngle += deltaTimeSeconds * 0.3f;
    planetOrbitAngle += deltaTimeSeconds * 0.5f;

    // Soarele: fix in origine, rotatie pe OY
    {
        glm::mat4 model = glm::mat4(1);
        model = glm::rotate(model, sunAngle, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(6));
        RenderColored(meshes["sphere"], model, glm::vec3(1.0f, 0.8f, 0.1f), true);
    }

    // Planeta demo pe orbita circulara in planul XOZ (Etapa 2 -> >= 5 planete + sateliti)
    {
        glm::mat4 model = glm::mat4(1);
        model = glm::rotate(model, planetOrbitAngle, glm::vec3(0, 1, 0));
        model = glm::translate(model, glm::vec3(20, 0, 0));
        model = glm::scale(model, glm::vec3(2));
        RenderColored(meshes["sphere"], model, glm::vec3(0.2f, 0.5f, 1.0f));
    }

    // Etapa 1 - verificare primitive: un rand de piese care se rotesc la z = 35.
    // De sters in Etapa 3, cand le folosim la nava.
    primitiveTestAngle += deltaTimeSeconds * 0.6f;
    {
        struct TestPrim { const char *mesh; glm::vec3 color; };
        const TestPrim prims[] = {
            { "hemisphere", glm::vec3(0.6f, 0.9f, 1.0f) },
            { "box",        glm::vec3(0.8f, 0.8f, 0.85f) },
            { "cone",       glm::vec3(1.0f, 0.4f, 0.1f) },
            { "prism",      glm::vec3(0.3f, 0.8f, 0.3f) },
            { "rect",       glm::vec3(0.9f, 0.2f, 0.3f) },
        };
        const int count = sizeof(prims) / sizeof(prims[0]);
        for (int i = 0; i < count; i++) {
            float x = (i - (count - 1) / 2.0f) * 5.0f;
            glm::mat4 model = glm::translate(glm::mat4(1), glm::vec3(x, 0, 35));
            model = glm::rotate(model, primitiveTestAngle, glm::vec3(0, 1, 0));
            model = glm::rotate(model, 0.4f, glm::vec3(1, 0, 0));
            model = glm::scale(model, glm::vec3(2));
            RenderColored(meshes[prims[i].mesh], model, prims[i].color);
        }
    }
}


void Tema2::FrameEnd()
{
}


void Tema2::RenderColored(Mesh *mesh, const glm::mat4 &modelMatrix,
                          const glm::vec3 &color, bool emissive)
{
    Shader *shader = shaders["Tema2Shader"];
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    glUseProgram(shader->program);

    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(projectionMatrix));

    glUniform3fv(glGetUniformLocation(shader->program, "object_color"), 1, glm::value_ptr(color));
    glUniform3f(glGetUniformLocation(shader->program, "light_position"), 0, 0, 0);
    glUniform1i(glGetUniformLocation(shader->program, "is_emissive"), emissive ? 1 : 0);

    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
}


void Tema2::OnInputUpdate(float deltaTime, int mods)
{
    // Deocamdata: camera libera de debug (RMB + WASD/QE), ca in Lab 5.
    // Etapa 4: aici vine controlul navei (W/S, Q/E, Shift/Z, A/D) normalizat + dependent de dt.
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
        float speed = 20.0f * deltaTime;
        if (window->KeyHold(GLFW_KEY_W)) camera->TranslateForward(speed);
        if (window->KeyHold(GLFW_KEY_S)) camera->TranslateForward(-speed);
        if (window->KeyHold(GLFW_KEY_A)) camera->TranslateRight(-speed);
        if (window->KeyHold(GLFW_KEY_D)) camera->TranslateRight(speed);
        if (window->KeyHold(GLFW_KEY_Q)) camera->TranslateUpward(-speed);
        if (window->KeyHold(GLFW_KEY_E)) camera->TranslateUpward(speed);
    }
}


void Tema2::OnKeyPress(int key, int mods)
{
    // Etapa 7: GLFW_KEY_SPACE -> proiectil; Etapa 9: GLFW_KEY_R -> restart din spectator
}


void Tema2::OnKeyRelease(int key, int mods)
{
}


void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
        float sensitivity = 0.002f;
        camera->RotateFirstPerson_OX(-sensitivity * deltaY);
        camera->RotateFirstPerson_OY(-sensitivity * deltaX);
    }
}


void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Etapa 7: click stanga -> proiectil (enuntul mentioneaza si Space)
}


void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}


void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


void Tema2::OnWindowResize(int width, int height)
{
    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 0.1f, 500.0f);
}

#include "lab_m1/Tema2/Tema2.h"
#include "lab_m1/Tema2/meshes_tema2.h"

#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>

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
    camera->Set(glm::vec3(0, 80, 130), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    camera->distanceToTarget = glm::length(glm::vec3(0, 80, 130));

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

    InitSolarSystem();

    shipPos = glm::vec3(0, 0, 90);
    shipYaw = 0;
    freeCamera = false;
    
    srand((unsigned int)time(NULL));
    InitAsteroids();
    InitAutoShips();
}


int Tema2::AddBody(float radius, glm::vec3 color, float orbitRadius, float orbitSpeed,
                   float startAngle, float spinSpeed, int parent, bool emissive)
{
    tema2::CelestialBody b;
    b.radius = radius;
    b.color = color;
    b.orbitRadius = orbitRadius;
    b.orbitSpeed = orbitSpeed;
    b.angle = startAngle;
    b.spinSpeed = spinSpeed;
    b.spin = 0;
    b.parent = parent;
    b.emissive = emissive;
    bodies.push_back(b);
    return (int)bodies.size() - 1;
}


void Tema2::InitSolarSystem()
{
    bodies.clear();

    // Soarele: in origine, mai mare decat orice planeta, rotit doar pe OY
    AddBody(6.0f, glm::vec3(1.0f, 0.8f, 0.1f), 0, 0, 0, 0.3f, -1, true);

    // Planete pe orbite 20 / 32 / 45 / 58 / 72 (harta e +-100).
    // Sistemele vecine nu se ating niciodata: in cel mai rau caz (planete aliniate,
    // sateliti orientati unul spre altul) distanta dintre orbite minus orbitele
    // satelitilor ramane mai mare decat suma razelor (cel mai stramt: P2-P3, 3.5 > 1.4).
    struct PlanetDef {
        float radius; glm::vec3 color; float orbit, speed, spinSpeed;
        float moonRadius; glm::vec3 moonColor; float moonOrbit, moonSpeed;
    };
    const PlanetDef planets[] = {
        { 1.5f, glm::vec3(0.75f, 0.55f, 0.40f), 20, 0.50f, 1.0f,  0.4f, glm::vec3(0.70f, 0.70f, 0.70f), 3.0f, 1.2f },
        { 2.5f, glm::vec3(0.90f, 0.70f, 0.35f), 32, 0.35f, 0.7f,  0.6f, glm::vec3(0.60f, 0.55f, 0.50f), 4.5f, 1.0f },
        { 3.0f, glm::vec3(0.20f, 0.50f, 1.00f), 45, 0.25f, 0.9f,  0.8f, glm::vec3(0.85f, 0.85f, 0.80f), 5.0f, 0.9f },
        { 2.0f, glm::vec3(0.85f, 0.30f, 0.20f), 58, 0.18f, 0.8f,  0.5f, glm::vec3(0.55f, 0.45f, 0.40f), 3.5f, 1.4f },
        { 4.0f, glm::vec3(0.65f, 0.50f, 0.90f), 72, 0.12f, 0.5f,  1.0f, glm::vec3(0.75f, 0.80f, 0.90f), 6.5f, 0.7f },
    };

    int i = 0;
    for (const PlanetDef &p : planets) {
        // Unghiuri de start diferite, ca planetele sa nu porneasca aliniate
        int planet = AddBody(p.radius, p.color, p.orbit, p.speed, 1.3f * i, p.spinSpeed, 0);
        AddBody(p.moonRadius, p.moonColor, p.moonOrbit, p.moonSpeed, 0.7f * i, 0.5f, planet);
        i++;
    }
}



// Pozitia parintelui + punctul de pe orbita. Acelasi sens ca glm::rotate(angle, OY)
// aplicat lui (orbitRadius, 0, 0). Soarele are orbitRadius = 0, deci ramane in origine.
glm::vec3 Tema2::WorldPos(int index) const
{
    const tema2::CelestialBody &b = bodies[index];
    glm::vec3 offset(b.orbitRadius * cosf(b.angle), 0, -b.orbitRadius * sinf(b.angle));
    if (b.parent < 0)
        return offset;
    return WorldPos(b.parent) + offset;
}



void Tema2::RenderShip(const glm::mat4 &shipMatrix)
{
    // 4 culori distincte: corp / cockpit / propulsoare / aripi
    const glm::vec3 bodyColor(0.75f, 0.75f, 0.8f);
    const glm::vec3 cockpitColor(0.3f, 0.8f, 1.0f);
    const glm::vec3 thrusterColor(1.0f, 0.45f, 0.1f);
    const glm::vec3 wingColor(0.8f, 0.15f, 0.2f);

    // Corp: lungimea pe Z (de la z = -1.25 in spate la z = +1.25 in fata)
    {
        glm::mat4 local = glm::scale(glm::mat4(1), glm::vec3(1.2f, 0.5f, 2.5f));
        RenderColored(meshes["box"], shipMatrix * local, bodyColor);
    }

    // Cockpit: semisfera asezata pe corp (y = 0.25), mutata spre fata (+z), alungita pe Z
    {
        glm::mat4 local = glm::translate(glm::mat4(1), glm::vec3(0, 0.25f, 0.4f));
        local = glm::scale(local, glm::vec3(0.45f, 0.35f, 0.6f));
        RenderColored(meshes["hemisphere"], shipMatrix * local, cockpitColor);
    }

    // side = +1 -> piesa din dreapta (+x), side = -1 -> piesa din stanga (-x)
    for (float side : { 1.0f, -1.0f }) {
        // Propulsor: conul are varful in (0,0,1) si baza la z = 0, cu fata spre -z,
        // deci baza e deja spre spate. Il scalam (raza 0.25, lungime 0.9) si il mutam
        // in spate: baza la z = -1.75, varful la z = -0.85 (intrat in corp).
        {
            glm::mat4 local = glm::translate(glm::mat4(1), glm::vec3(side * 0.35f, 0, -1.75f));
            local = glm::scale(local, glm::vec3(0.25f, 0.25f, 0.9f));
            RenderColored(meshes["cone"], shipMatrix * local, thrusterColor);
        }

        // Aripa: prisma are triunghiul in XY (varful pe +y) si grosimea pe Z.
        // 1. scale: baza triunghiului 1.6 (devine coarda, pe Z), inaltimea 1.4
        //    (devine anvergura, spre exterior), grosimea 0.08 (devine pe Y)
        // 2. rotate pe OZ apoi pe OX: varful (+y) ajunge spre exterior (side * x),
        //    baza (x) ajunge pe Z, grosimea (z) ajunge pe Y
        // 3. translate: baza triunghiului lipita de flancul corpului (x = 0.6),
        //    varful aripii la x = 2.0, putin spre spate (z = -0.2)
        {
            glm::mat4 local = glm::translate(glm::mat4(1), glm::vec3(side * 1.3f, 0, -0.2f));
            local = glm::rotate(local, -side * glm::half_pi<float>(), glm::vec3(1, 0, 0));
            local = glm::rotate(local, -side * glm::half_pi<float>(), glm::vec3(0, 0, 1));
            local = glm::scale(local, glm::vec3(1.6f, 1.4f, 0.08f));
            RenderColored(meshes["prism"], shipMatrix * local, wingColor);
        }
    }
}


glm::vec3 Tema2::ShipForward() const
{
    return glm::vec3(sinf(shipYaw), 0, cosf(shipYaw));
}


void Tema2::UpdateFollowCamera()
{
    glm::vec3 up(0, 1, 0);
    glm::vec3 forward = ShipForward();

    glm::vec3 cameraPos = shipPos - forward * CAMERA_BACK + up * CAMERA_UP;
    glm::vec3 target = shipPos + forward * CAMERA_AHEAD;
    camera->Set(cameraPos, target, up);
}



float Tema2::RandomFloat(float min, float max)
{
    // rand() da un intreg in [0, RAND_MAX]; impartit la RAND_MAX devine un numar in [0, 1]
    float t = rand() / (float)RAND_MAX;
    return min + (max - min) * t;
}


glm::vec3 Tema2::RandomFreePosition(float radius)
{
    // Lasam o margine fata de limita hartii, ca obiectul sa nu apara chiar pe ea
    float limit = MAP_LIMIT - 10.0f;

    glm::vec3 pos(0, 0, 0);
    for (int attempt = 0; attempt < 100; attempt++) {
        pos = glm::vec3(RandomFloat(-limit, limit), RandomFloat(-limit, limit), RandomFloat(-limit, limit));

        bool free = true;

        // Nu peste Soare, planete sau sateliti (cu o marja de 3 unitati)
        for (int i = 0; i < (int)bodies.size(); i++) {
            if (glm::distance(pos, WorldPos(i)) < bodies[i].radius + radius + 3.0f) {
                free = false;
            }
        }

        // Nu chiar langa nava jucatorului (marja mai mare, sa nu fie lovita la start)
        if (glm::distance(pos, shipPos) < SHIP_RADIUS + radius + 10.0f) {
            free = false;
        }

        if (free) {
            return pos;
        }
    }
    return pos;   // dupa 100 de incercari ramanem cu ultima pozitie (practic nu se intampla)
}


void Tema2::InitAsteroids()
{
    asteroids.clear();

    for (int i = 0; i < ASTEROID_COUNT; i++) {
        tema2::Asteroid a;
        a.radius = RandomFloat(0.8f, 2.5f);
        a.pos = RandomFreePosition(a.radius);

        // Directie aleatoare: un vector cu componente in [-1, 1], normalizat (lungime 1)
        glm::vec3 direction(0, 0, 0);
        while (glm::length(direction) < 0.1f) {
            direction = glm::vec3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
        }
        direction = glm::normalize(direction);
        a.velocity = direction * RandomFloat(3.0f, 8.0f);

        // Nuante de maro / gri, diferite pentru fiecare asteroid
        a.color = glm::vec3(RandomFloat(0.4f, 0.7f), RandomFloat(0.3f, 0.55f), RandomFloat(0.2f, 0.45f));

        asteroids.push_back(a);
    }
}


void Tema2::InitAutoShips()
{
    autoShips.clear();

    for (int i = 0; i < AUTO_SHIP_COUNT; i++) {
        tema2::AutoShip ship;
        ship.pos = RandomFreePosition(SHIP_RADIUS);

        // Directie aleatoare doar in planul XOZ (y = 0), ca inaltimea sa ramana constanta.
        // Un unghi aleator pe cerc -> (sin, 0, cos), aceeasi conventie ca la nava jucatorului.
        float angle = RandomFloat(0.0f, 2.0f * glm::pi<float>());
        glm::vec3 direction(sinf(angle), 0, cosf(angle));
        ship.velocity = direction * RandomFloat(8.0f, 12.0f);

        autoShips.push_back(ship);
    }
}


void Tema2::BounceInsideMap(glm::vec3 &pos, glm::vec3 &velocity, float radius)
{
    // Pe fiecare axa (0 = x, 1 = y, 2 = z): daca sfera a iesit din harta si inca se
    // indeparteaza, inversam componenta vitezei pe axa aceea -> se intoarce spre interior.
    // Verificarea sensului vitezei evita "tremuratul": daca obiectul e deja intors,
    // nu il mai inversam inca o data in cadrul urmator.
    for (int axis = 0; axis < 3; axis++) {
        if (pos[axis] + radius > MAP_LIMIT && velocity[axis] > 0) {
            velocity[axis] = -velocity[axis];
        }
        if (pos[axis] - radius < -MAP_LIMIT && velocity[axis] < 0) {
            velocity[axis] = -velocity[axis];
        }
    }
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
    // Etapa 5: camera se muta dupa nava inainte sa desenam ceva in cadrul asta
    if (!freeCamera) {
        UpdateFollowCamera();
    }

    // Etapa 2: miscarea si desenarea sistemului solar
    for (tema2::CelestialBody &b : bodies) {
        b.angle += b.orbitSpeed * deltaTimeSeconds;
        b.spin += b.spinSpeed * deltaTimeSeconds;
    }
    for (int i = 0; i < (int)bodies.size(); i++) {
        const tema2::CelestialBody &b = bodies[i];
        glm::mat4 model = glm::translate(glm::mat4(1), WorldPos(i));
        model = glm::rotate(model, b.spin, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(b.radius));
        RenderColored(meshes["sphere"], model, b.color, b.emissive);
    }

    // Etapa 3: nava, temporar fixa, in afara orbitelor (cea mai departata ajunge la ~80)

    // Etapa 4: matricea navei = intai rotatia pe OY (yaw), apoi mutarea in pozitia ei
    // Etapa 6: asteroizii - deplasare in linie dreapta, intoarcere la margini, desenare
    for (tema2::Asteroid &a : asteroids) {
        a.pos += a.velocity * deltaTimeSeconds;
        BounceInsideMap(a.pos, a.velocity, a.radius);

        // Aceeasi sfera unitate, scalata la raza fiecarui asteroid
        glm::mat4 model = glm::translate(glm::mat4(1), a.pos);
        model = glm::scale(model, glm::vec3(a.radius));
        RenderColored(meshes["sphere"], model, a.color);
    }

    // Etapa 6: navele autonome - la fel ca asteroizii, dar desenate cu modelul navei,
    // rotite pe OY ca botul (+z in model) sa arate in directia de zbor
    for (tema2::AutoShip &ship : autoShips) {
        ship.pos += ship.velocity * deltaTimeSeconds;
        BounceInsideMap(ship.pos, ship.velocity, SHIP_RADIUS);

        // forward = (sin yaw, 0, cos yaw) trebuie sa fie paralel cu velocity -> yaw = atan2(v.x, v.z)
        float yaw = atan2f(ship.velocity.x, ship.velocity.z);
        glm::mat4 model = glm::translate(glm::mat4(1), ship.pos);
        model = glm::rotate(model, yaw, glm::vec3(0, 1, 0));
        RenderShip(model);
    }

    glm::mat4 shipMatrix = glm::translate(glm::mat4(1), shipPos);
    shipMatrix = glm::rotate(shipMatrix, shipYaw, glm::vec3(0, 1, 0));
    RenderShip(shipMatrix);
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
    // Camera libera (C): click dreapta tinut + WASD/QE, ca in Lab 5; nava sta pe loc
    if (freeCamera) {
        if (window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
            float speed = 20.0f * deltaTime;
            if (window->KeyHold(GLFW_KEY_W)) camera->TranslateForward(speed);
            if (window->KeyHold(GLFW_KEY_S)) camera->TranslateForward(-speed);
            if (window->KeyHold(GLFW_KEY_A)) camera->TranslateRight(-speed);
            if (window->KeyHold(GLFW_KEY_D)) camera->TranslateRight(speed);
            if (window->KeyHold(GLFW_KEY_Q)) camera->TranslateUpward(-speed);
            if (window->KeyHold(GLFW_KEY_E)) camera->TranslateUpward(speed);
        }
        return;
    }

    // Etapa 4: controlul navei
    // Directiile navei, calculate din yaw (orizontale, perpendiculare intre ele)
    glm::vec3 up(0, 1, 0);
    glm::vec3 forward = ShipForward();
    glm::vec3 right = glm::normalize(glm::cross(forward, up));

    // Adunam directiile tastelor apasate
    glm::vec3 direction(0, 0, 0);
    if (window->KeyHold(GLFW_KEY_W))          direction += forward;
    if (window->KeyHold(GLFW_KEY_S))          direction -= forward;
    if (window->KeyHold(GLFW_KEY_E))          direction += right;
    if (window->KeyHold(GLFW_KEY_Q))          direction -= right;
    if (window->KeyHold(GLFW_KEY_LEFT_SHIFT)) direction += up;
    if (window->KeyHold(GLFW_KEY_Z))          direction -= up;

    // Normalizam: aceeasi viteza si pe diagonala (W + E sau W + Shift)
    if (glm::length(direction) > 0) {
        direction = glm::normalize(direction);
        shipPos += direction * SHIP_SPEED * deltaTime;
    }

    // Rotatie pe OY (yaw): A spre stanga, D spre dreapta, dependenta de dt
    if (window->KeyHold(GLFW_KEY_A)) shipYaw += SHIP_ROT_SPEED * deltaTime;
    if (window->KeyHold(GLFW_KEY_D)) shipYaw -= SHIP_ROT_SPEED * deltaTime;
}


void Tema2::OnKeyPress(int key, int mods)
{
    // Etapa 7: GLFW_KEY_SPACE -> proiectil; Etapa 9: GLFW_KEY_R -> restart din spectator

    // C: comuta intre camera navei si camera libera
    if (key == GLFW_KEY_C) {
        freeCamera = !freeCamera;
    }
}


void Tema2::OnKeyRelease(int key, int mods)
{
}


void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (freeCamera && window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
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

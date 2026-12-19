#include "lab_m1/Tema2/Tema2.h"
#include "lab_m1/Tema2/meshes_tema2.h"

#include <vector>
#include <string>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>

using namespace std;
using namespace m1;


// Etapa 0: scena Tema2 (constructor)
Tema2::Tema2()
{
}


// Etapa 0: scena Tema2 (destructor)
Tema2::~Tema2()
{
    delete camera;
}


// Etapa 0: initializarea scenei (fiecare bloc are etapa lui)
void Tema2::Init()
{
    // Etapa 0: camera proprie (din Lab 5); in Etapa 5 devine third-person dupa nava
    camera = new tema2::Camera();
    camera->Set(glm::vec3(0, 80, 130), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
    camera->distanceToTarget = glm::length(glm::vec3(0, 80, 130));

    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 0.1f, 500.0f);

    // Etapa 0: shader propriu - culoare uniforma + difuz de la Soare
    {
        Shader *shader = new Shader("Tema2Shader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "VertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "FragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // A7: shader pentru cer (gradient dupa directia de privire)
    {
        Shader *shader = new Shader("SkyShader");
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "SkyVertexShader.glsl"), GL_VERTEX_SHADER);
        shader->AddShader(PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", "SkyFragmentShader.glsl"), GL_FRAGMENT_SHADER);
        shader->CreateAndLink();
        shaders[shader->GetName()] = shader;
    }

    // Etapa 1: mesh-uri generate in cod (culoarea reala vine din uniforma object_color)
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
    {
        // A8: inelul planetar
        Mesh *m = meshes_tema2::CreateRing("ring", RING_INNER, RING_OUTER, 64, glm::vec3(1));
        meshes[m->GetMeshID()] = m;
    }

    // Etapa 2: sistemul solar
    InitSolarSystem();

    // Etapa 4: starea navei jucatorului
    shipPos = glm::vec3(0, 0, 90);
    shipYaw = 0;
    shipVelocity = glm::vec3(0);   // A4: nava porneste nemiscata

    // Etapa 5: pornim cu camera care urmareste nava
    freeCamera = false;

    // Etapa 8: durabilitate maxima la pornire
    hp = MAX_HP;

    // Etapa 9: nava exista la pornire
    shipAlive = true;

    // Etapa 6: asteroizi si nave autonome
    srand((unsigned int)time(NULL));
    InitAsteroids();
    InitAutoShips();
}


// Etapa 2: sistemul solar - adauga un corp ceresc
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


// Etapa 2: sistemul solar - Soarele, 5 planete, cate un satelit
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



// Etapa 2: sistemul solar - pozitia curenta a unui corp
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



// Etapa 3: modelul navei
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

    // side = +1 -> piesa din stanga navei (+x), side = -1 -> piesa din dreapta (-x)
    // (privita din spate, cu botul spre +z, dreapta navei e -x)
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


// Etapa 4: controlul navei - directia botului
glm::vec3 Tema2::ShipForward() const
{
    return glm::vec3(sinf(shipYaw), 0, cosf(shipYaw));
}


// Etapa 5: camera third-person
void Tema2::UpdateFollowCamera()
{
    glm::vec3 up(0, 1, 0);
    glm::vec3 forward = ShipForward();

    glm::vec3 cameraPos = shipPos - forward * CAMERA_BACK + up * CAMERA_UP;
    glm::vec3 target = shipPos + forward * CAMERA_AHEAD;
    camera->Set(cameraPos, target, up);
}



// Etapa 6: numere aleatoare
float Tema2::RandomFloat(float min, float max)
{
    // rand() da un intreg in [0, RAND_MAX]; impartit la RAND_MAX devine un numar in [0, 1]
    float t = rand() / (float)RAND_MAX;
    return min + (max - min) * t;
}


// Etapa 6: pozitie aleatoare libera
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


// Etapa 6: asteroizi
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

        // Etapa 9: ID fix + nu e lovit la creare
        a.id = ID_ASTEROID_BASE + i;
        a.dying = false;
        a.dyingTime = 0;

        asteroids.push_back(a);
    }
}


// Etapa 6: nave autonome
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

        // Etapa 9: ID fix + nu e lovita la creare
        ship.id = ID_AUTOSHIP_BASE + i;
        ship.dying = false;
        ship.dyingTime = 0;

        autoShips.push_back(ship);
    }
}


// Etapa 6: intoarcerea la limitele hartii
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


// Etapa 7: coliziuni - detectie
bool Tema2::SpheresTouch(const glm::vec3 &pA, float rA, const glm::vec3 &pB, float rB) const
{
    return glm::distance(pA, pB) <= rA + rB;
}


// Etapa 7: coliziuni - normala de contact
glm::vec3 Tema2::ContactNormal(const glm::vec3 &pA, const glm::vec3 &pB) const
{
    glm::vec3 diff = pA - pB;
    float d = glm::length(diff);
    if (d < 0.0001f) {
        return glm::vec3(0, 1, 0);   // centrele coincid: alegem o directie valida oarecare
    }
    return diff / d;
}


// Etapa 7: coliziuni - separare (se misca doar A)
void Tema2::PushOut(glm::vec3 &pA, float rA, const glm::vec3 &pB, float rB)
{
    // overlap = cat de adanc a intrat A in B; mutam A exact cu atat pe normala
    float overlap = rA + rB - glm::distance(pA, pB);
    if (overlap > 0) {
        pA += ContactNormal(pA, pB) * overlap;
    }
}


// Etapa 7: coliziuni - separare (se misca amandoua)
void Tema2::PushApart(glm::vec3 &pA, float rA, glm::vec3 &pB, float rB)
{
    // Fiecare face jumatate din drum, in sensuri opuse
    float overlap = rA + rB - glm::distance(pA, pB);
    if (overlap > 0) {
        glm::vec3 n = ContactNormal(pA, pB);
        pA += n * (overlap / 2);
        pB -= n * (overlap / 2);
    }
}


// Etapa 8: durabilitate - o singura pierdere per contact
void Tema2::RegisterHit(int id, float damage)
{
    touchingNow.insert(id);

    // Era atins si in cadrul anterior -> acelasi contact, nu mai scadem
    if (touchingPrev.count(id) == 0) {
        hp -= damage;
        cout << "Impact (id " << id << "): -" << damage << " -> durabilitate " << hp << endl;
    }
}


// Etapa 7: coliziuni - toate perechile
void Tema2::HandleCollisions()
{
    // Ricoseu fata de un obiect fix: glm::reflect intoarce componenta vitezei de pe normala,
    // doar daca obiectul se apropie (dot < 0), altfel l-am intoarce inapoi spre obstacol.
    // Etapa 9: obiectele lovite de proiectil (dying) nu mai participa la coliziuni.

    // Etapa 8: incepem un cadru nou de contacte
    touchingNow.clear();

    // Etapa 9: o nava distrusa nu mai loveste nimic
    if (shipAlive) {
        // 1. Nava jucatorului <-> Soare, planete, sateliti: se misca doar nava
        //    Etapa 8: Soarele (indexul 0) scade 20, planetele si satelitii 15
        for (int i = 0; i < (int)bodies.size(); i++) {
            glm::vec3 bodyPos = WorldPos(i);
            if (SpheresTouch(shipPos, SHIP_RADIUS + CONTACT_MARGIN, bodyPos, bodies[i].radius)) {
                RegisterHit(i, i == 0 ? DAMAGE_SUN : DAMAGE_BODY);
                BounceShip(ContactNormal(shipPos, bodyPos));          // A4: ricoseu
                PushOut(shipPos, SHIP_RADIUS, bodyPos, bodies[i].radius);
            }
        }

        // 2. Nava jucatorului <-> asteroizi: se misca amandoi, iar asteroidul ricoseaza
        //    Etapa 8: asteroidul scade 10
        for (tema2::Asteroid &a : asteroids) {
            if (a.dying) continue;
            if (SpheresTouch(shipPos, SHIP_RADIUS + CONTACT_MARGIN, a.pos, a.radius)) {
                RegisterHit(a.id, DAMAGE_ASTEROID);
                glm::vec3 n = ContactNormal(a.pos, shipPos);    // de la nava spre asteroid
                if (glm::dot(a.velocity, n) < 0) {
                    a.velocity = glm::reflect(a.velocity, n);
                }
                BounceShip(-n);                                       // A4: ricoseu (normala spre nava)
                PushApart(shipPos, SHIP_RADIUS, a.pos, a.radius);
            }
        }

        // 3. Nava jucatorului <-> nave autonome: se misca doar nava jucatorului
        //    Etapa 8: nava autonoma scade 5
        for (tema2::AutoShip &s : autoShips) {
            if (s.dying) continue;
            if (SpheresTouch(shipPos, SHIP_RADIUS + CONTACT_MARGIN, s.pos, SHIP_RADIUS)) {
                RegisterHit(s.id, DAMAGE_SHIP);
                BounceShip(ContactNormal(shipPos, s.pos));            // A4: ricoseu
                PushOut(shipPos, SHIP_RADIUS, s.pos, SHIP_RADIUS);
            }
        }
    }

    // 4. Asteroizi <-> Soare, planete, sateliti: se misca doar asteroidul, si ricoseaza
    for (tema2::Asteroid &a : asteroids) {
        if (a.dying) continue;
        for (int i = 0; i < (int)bodies.size(); i++) {
            glm::vec3 bodyPos = WorldPos(i);
            if (SpheresTouch(a.pos, a.radius, bodyPos, bodies[i].radius)) {
                glm::vec3 n = ContactNormal(a.pos, bodyPos);
                if (glm::dot(a.velocity, n) < 0) {
                    a.velocity = glm::reflect(a.velocity, n);
                }
                PushOut(a.pos, a.radius, bodyPos, bodies[i].radius);
            }
        }
    }

    // 5. Asteroizi <-> asteroizi: fiecare pereche o singura data (j incepe de la i + 1);
    //    se misca amandoi si isi schimba componentele vitezei de pe normala (ca bilele de biliard)
    for (int i = 0; i < (int)asteroids.size(); i++) {
        for (int j = i + 1; j < (int)asteroids.size(); j++) {
            tema2::Asteroid &a = asteroids[i];
            tema2::Asteroid &b = asteroids[j];
            if (a.dying || b.dying) continue;
            if (SpheresTouch(a.pos, a.radius, b.pos, b.radius)) {
                glm::vec3 n = ContactNormal(a.pos, b.pos);    // de la b spre a
                float approach = glm::dot(a.velocity - b.velocity, n);
                if (approach < 0) {
                    a.velocity -= approach * n;
                    b.velocity += approach * n;
                }
                PushApart(a.pos, a.radius, b.pos, b.radius);
            }
        }
    }

    // 6. Asteroizi <-> nave autonome: se misca doar asteroidul (nava isi pastreaza
    //    traseul si inaltimea constanta), iar asteroidul ricoseaza
    for (tema2::Asteroid &a : asteroids) {
        if (a.dying) continue;
        for (tema2::AutoShip &s : autoShips) {
            if (s.dying) continue;
            if (SpheresTouch(a.pos, a.radius, s.pos, SHIP_RADIUS)) {
                glm::vec3 n = ContactNormal(a.pos, s.pos);
                if (glm::dot(a.velocity, n) < 0) {
                    a.velocity = glm::reflect(a.velocity, n);
                }
                PushOut(a.pos, a.radius, s.pos, SHIP_RADIUS);
            }
        }
    }

    // Etapa 8: contactele de acum devin "cadrul anterior" pentru cadrul urmator
    touchingPrev = touchingNow;
}


// A4: ricoseul navei jucatorului la impact (altfel, cu inertie, ar apasa la nesfarsit in obstacol)
// V <- V - (1 + e)(V . n) n, doar daca nava se apropie de obstacol (V . n < 0)
void Tema2::BounceShip(const glm::vec3 &normal)
{
    float approach = glm::dot(shipVelocity, normal);
    if (approach < 0) {
        shipVelocity -= (1.0f + SHIP_RESTITUTION) * approach * normal;
    }
}


// Etapa 9: lansarea unui proiectil
void Tema2::FireProjectile()
{
    glm::vec3 forward = ShipForward();

    tema2::Projectile p;
    // Imediat in afara sferei de coliziune a navei, ca sa nu o loveasca pe ea
    p.pos = shipPos + forward * (SHIP_RADIUS + PROJECTILE_RADIUS + 0.1f);
    p.direction = forward;      // directia de la lansare, ramane fixa
    p.traveled = 0;
    projectiles.push_back(p);
}


// Etapa 9: miscarea proiectilelor, primul impact si distanta maxima
void Tema2::UpdateProjectiles(float deltaTime)
{
    for (tema2::Projectile &p : projectiles) {
        float step = PROJECTILE_SPEED * deltaTime;
        p.pos += p.direction * step;
        p.traveled += step;

        bool hit = false;

        // Distanta maxima atinsa -> dispare
        if (p.traveled > PROJECTILE_MAX_DIST) {
            hit = true;
        }

        // Soarele, planetele si satelitii absorb proiectilul
        for (int i = 0; i < (int)bodies.size() && !hit; i++) {
            if (SpheresTouch(p.pos, PROJECTILE_RADIUS, WorldPos(i), bodies[i].radius)) {
                hit = true;
            }
        }

        // Asteroid lovit -> intra in animatia de disparitie
        for (tema2::Asteroid &a : asteroids) {
            if (hit || a.dying) continue;
            if (SpheresTouch(p.pos, PROJECTILE_RADIUS, a.pos, a.radius)) {
                a.dying = true;
                a.dyingTime = 0;
                hit = true;
                SpawnParticles(p.pos, a.color);     // A6: fragmente din punctul de impact
            }
        }

        // Nava autonoma lovita -> la fel, si nu mai zboara
        for (tema2::AutoShip &s : autoShips) {
            if (hit || s.dying) continue;
            if (SpheresTouch(p.pos, PROJECTILE_RADIUS, s.pos, SHIP_RADIUS)) {
                s.dying = true;
                s.dyingTime = 0;
                hit = true;
            }
        }

        // Marcam proiectilul pentru stergere (traveled negativ = "de sters")
        if (hit) {
            p.traveled = -1;
        }
    }

    // Stergem proiectilele marcate (nu putem sterge in timp ce parcurgem vectorul)
    projectiles.erase(std::remove_if(projectiles.begin(), projectiles.end(),
                                     [](const tema2::Projectile &p) { return p.traveled < 0; }),
                      projectiles.end());
}


// Etapa 9: animatia de disparitie si eliminarea completa din scena
void Tema2::UpdateDying(float deltaTime)
{
    for (tema2::Asteroid &a : asteroids) {
        if (a.dying) a.dyingTime += deltaTime;
    }
    for (tema2::AutoShip &s : autoShips) {
        if (s.dying) s.dyingTime += deltaTime;
    }

    asteroids.erase(std::remove_if(asteroids.begin(), asteroids.end(),
                                   [](const tema2::Asteroid &a) { return a.dying && a.dyingTime >= DYING_DURATION; }),
                    asteroids.end());
    autoShips.erase(std::remove_if(autoShips.begin(), autoShips.end(),
                                   [](const tema2::AutoShip &s) { return s.dying && s.dyingTime >= DYING_DURATION; }),
                    autoShips.end());
}


// A6: fragmentele unui asteroid distrus
void Tema2::SpawnParticles(const glm::vec3 &impactPoint, const glm::vec3 &color)
{
    for (int i = 0; i < PARTICLE_COUNT; i++) {
        tema2::Particle pt;

        // Directie aleatoare in toate sensurile (ca la asteroizi: vector in [-1, 1]^3, normalizat)
        glm::vec3 direction(0, 0, 0);
        while (glm::length(direction) < 0.1f) {
            direction = glm::vec3(RandomFloat(-1, 1), RandomFloat(-1, 1), RandomFloat(-1, 1));
        }
        direction = glm::normalize(direction);

        // Pornesc din apropierea punctului de impact si se indeparteaza de el
        pt.pos = impactPoint + direction * RandomFloat(0.0f, 0.5f);
        pt.velocity = direction * RandomFloat(5.0f, 15.0f);
        pt.size = RandomFloat(0.15f, 0.4f);
        pt.maxLife = RandomFloat(0.6f, 1.2f);
        pt.life = pt.maxLife;

        // Culoarea asteroidului, usor mai deschisa sau mai inchisa pentru fiecare fragment
        pt.color = glm::clamp(color * RandomFloat(0.8f, 1.3f), glm::vec3(0), glm::vec3(1));

        particles.push_back(pt);
    }
}


// A6: miscarea, micsorarea (la desenare) si disparitia fragmentelor
void Tema2::UpdateParticles(float deltaTime)
{
    for (tema2::Particle &pt : particles) {
        pt.pos += pt.velocity * deltaTime;
        pt.life -= deltaTime;
    }

    // Fragmentele expirate dispar complet (acelasi tipar ca la proiectile)
    particles.erase(std::remove_if(particles.begin(), particles.end(),
                                   [](const tema2::Particle &pt) { return pt.life <= 0; }),
                    particles.end());
}


// Etapa 9: restart din modul spectator
void Tema2::ResetGame()
{
    InitSolarSystem();

    // Nava noua intr-un loc liber, cu botul spre Soare
    shipPos = RandomFreePosition(SHIP_RADIUS);
    shipYaw = atan2f(-shipPos.x, -shipPos.z);
    shipVelocity = glm::vec3(0);   // A4: nava noua porneste nemiscata

    // Dupa nava, ca asteroizii si navele autonome sa nu apara peste ea
    InitAsteroids();
    InitAutoShips();
    projectiles.clear();
    particles.clear();     // A6

    hp = MAX_HP;
    touchingNow.clear();
    touchingPrev.clear();

    shipAlive = true;
    freeCamera = false;
    cout << "Joc nou: durabilitate " << hp << endl;
}


// Etapa 0: inceputul cadrului
void Tema2::FrameStart()
{
    glClearColor(0.01f, 0.01f, 0.04f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Pe Retina (macOS) rezolutia e deja in pixeli de framebuffer
    glm::ivec2 resolution = window->GetResolution(true);
    glViewport(0, 0, resolution.x, resolution.y);
}


// Etapa 0: actualizarea cadrului (fiecare bloc are etapa lui)
void Tema2::Update(float deltaTimeSeconds)
{
    // ---------- 1. Miscarea (viteza navei a fost schimbata de taste in OnInputUpdate) ----------

    // Etapa 2: unghiurile de pe orbita si rotatia proprie
    for (tema2::CelestialBody &b : bodies) {
        b.angle += b.orbitSpeed * deltaTimeSeconds;
        b.spin += b.spinSpeed * deltaTimeSeconds;
    }

    // Etapa 6: asteroizii - linie dreapta, intoarcere la marginile hartii
    // Etapa 9: cei loviti nu se mai misca
    for (tema2::Asteroid &a : asteroids) {
        if (a.dying) continue;
        a.pos += a.velocity * deltaTimeSeconds;
        BounceInsideMap(a.pos, a.velocity, a.radius);
    }

    // Etapa 6: navele autonome - la fel, la inaltime constanta
    // Etapa 9: cele lovite isi inceteaza pilotajul
    for (tema2::AutoShip &s : autoShips) {
        if (s.dying) continue;
        s.pos += s.velocity * deltaTimeSeconds;
        BounceInsideMap(s.pos, s.velocity, SHIP_RADIUS);
    }

    // A4: nava jucatorului aluneca cu viteza curenta (P <- P + V * dt), si fara taste apasate
    if (shipAlive) {
        shipPos += shipVelocity * deltaTimeSeconds;
    }

    // ---------- 2. Etapa 7: coliziunile (dupa ce s-a miscat tot, inainte de desen) ----------
    HandleCollisions();

    // ---------- 3. Etapa 9: proiectilele (miscare, primul impact, distanta maxima) ----------
    UpdateProjectiles(deltaTimeSeconds);

    // ---------- 4. Etapa 9: distrugerea navei -> modul spectator ----------
    if (shipAlive && hp <= 0) {
        shipAlive = false;
        freeCamera = true;      // camera ramane unde era si devine libera
        cout << "Nava distrusa! Mod spectator: click dreapta + WASD/QE + mouse, R = joc nou" << endl;
    }

    // ---------- 5. Etapa 9: animatiile de disparitie ----------
    UpdateDying(deltaTimeSeconds);

    // A6: fragmentele asteroizilor distrusi
    UpdateParticles(deltaTimeSeconds);

    // ---------- 6. Etapa 5: camera, dupa pozitia finala a navei ----------
    if (!freeCamera) {
        UpdateFollowCamera();
    }

    // ---------- 7. Desenarea ----------

    // A7: cerul primul, fara scriere in depth buffer -> restul scenei se deseneaza peste el
    RenderSky();

    // Etapa 2: Soarele, planetele si satelitii
    for (int i = 0; i < (int)bodies.size(); i++) {
        const tema2::CelestialBody &b = bodies[i];
        glm::mat4 model = glm::translate(glm::mat4(1), WorldPos(i));
        model = glm::rotate(model, b.spin, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(b.radius));
        RenderColored(meshes["sphere"], model, b.color, b.emissive);
    }

    // A8: inelul planetar - urmeaza pozitia planetei (WorldPos), usor inclinat.
    // Desenat cu culoare plina (emissive), ca sa se vada la fel din ambele parti
    // (culling-ul e oprit, deci ambele fete sunt desenate). Doar vizual: fara coliziuni.
    {
        glm::mat4 model = glm::translate(glm::mat4(1), WorldPos(RING_BODY_INDEX));
        model = glm::rotate(model, RING_TILT, glm::vec3(1, 0, 0));
        RenderColored(meshes["ring"], model, glm::vec3(0.65f, 0.75f, 0.95f), true);
    }

    // Etapa 6: asteroizii - aceeasi sfera unitate, scalata la raza fiecaruia
    // Etapa 9: cei loviti se micsoreaza de la 1 la 0 in DYING_DURATION secunde
    for (const tema2::Asteroid &a : asteroids) {
        float scale = a.dying ? 1.0f - a.dyingTime / DYING_DURATION : 1.0f;
        glm::mat4 model = glm::translate(glm::mat4(1), a.pos);
        model = glm::scale(model, glm::vec3(a.radius * scale));
        RenderColored(meshes["sphere"], model, a.color);
    }

    // Etapa 6: navele autonome - modelul navei (Etapa 3), rotit ca botul sa arate in directia de zbor
    // (forward = (sin yaw, 0, cos yaw) paralel cu velocity -> yaw = atan2(v.x, v.z))
    // Etapa 9: cele lovite se micsoreaza la fel
    for (const tema2::AutoShip &s : autoShips) {
        float scale = s.dying ? 1.0f - s.dyingTime / DYING_DURATION : 1.0f;
        float yaw = atan2f(s.velocity.x, s.velocity.z);
        glm::mat4 model = glm::translate(glm::mat4(1), s.pos);
        model = glm::rotate(model, yaw, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(scale));
        RenderShip(model);
    }

    // A6: fragmentele - cuburi mici care se micsoreaza pe masura ce le scade viata
    for (const tema2::Particle &pt : particles) {
        float scale = pt.size * (pt.life / pt.maxLife);
        glm::mat4 model = glm::translate(glm::mat4(1), pt.pos);
        model = glm::scale(model, glm::vec3(scale));
        RenderColored(meshes["box"], model, pt.color);
    }

    // Etapa 9: proiectilele - sfere mici, galbene, cu culoare plina (usor de vazut)
    for (const tema2::Projectile &p : projectiles) {
        glm::mat4 model = glm::translate(glm::mat4(1), p.pos);
        model = glm::scale(model, glm::vec3(PROJECTILE_RADIUS));
        RenderColored(meshes["sphere"], model, glm::vec3(1.0f, 1.0f, 0.3f), true);
    }

    // Etapa 3 + 4: nava jucatorului - intai rotatia pe OY (yaw), apoi mutarea in pozitia ei
    // Etapa 9: doar daca nu a fost distrusa
    if (shipAlive) {
        glm::mat4 shipMatrix = glm::translate(glm::mat4(1), shipPos);
        shipMatrix = glm::rotate(shipMatrix, shipYaw, glm::vec3(0, 1, 0));
        RenderShip(shipMatrix);
    }

    // Etapa 8: bara de durabilitate, ultima (peste scena)
    RenderHUD();
}


// Etapa 0: sfarsitul cadrului
void Tema2::FrameEnd()
{
}


// Etapa 8: desenare cu matrici date ca parametri (scena: camera; HUD: ecran)
void Tema2::DrawMesh(Mesh *mesh, const glm::mat4 &modelMatrix, const glm::mat4 &viewMatrix,
                     const glm::mat4 &projection, const glm::vec3 &color, bool emissive)
{
    Shader *shader = shaders["Tema2Shader"];
    if (!mesh || !shader || !shader->GetProgramID())
        return;

    glUseProgram(shader->program);

    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(modelMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(viewMatrix));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glUniform3fv(glGetUniformLocation(shader->program, "object_color"), 1, glm::value_ptr(color));
    glUniform3f(glGetUniformLocation(shader->program, "light_position"), 0, 0, 0);
    glUniform1i(glGetUniformLocation(shader->program, "is_emissive"), emissive ? 1 : 0);

    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
}


// A7: sfera cerului - urmeaza camera, deci pare la infinit oriunde ai zbura
void Tema2::RenderSky()
{
    Shader *shader = shaders["SkyShader"];
    if (!shader || !shader->GetProgramID())
        return;

    glm::mat4 model = glm::translate(glm::mat4(1), camera->position);
    model = glm::scale(model, glm::vec3(SKY_RADIUS));

    glUseProgram(shader->program);
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "View"), 1, GL_FALSE, glm::value_ptr(camera->GetViewMatrix()));
    glUniformMatrix4fv(glGetUniformLocation(shader->program, "Projection"), 1, GL_FALSE, glm::value_ptr(projectionMatrix));

    // Jos: aproape negru; orizont: albastru-violet; sus: mov
    glUniform3f(glGetUniformLocation(shader->program, "color_bottom"), 0.01f, 0.01f, 0.04f);
    glUniform3f(glGetUniformLocation(shader->program, "color_horizon"), 0.10f, 0.08f, 0.25f);
    glUniform3f(glGetUniformLocation(shader->program, "color_top"), 0.22f, 0.06f, 0.30f);

    // Cerul nu scrie adancime: nu acopera nimic din ce se deseneaza dupa el.
    // Culling-ul e oprit in scena, deci se vede si fata interioara a sferei.
    glDepthMask(GL_FALSE);
    Mesh *mesh = meshes["sphere"];
    glBindVertexArray(mesh->GetBuffers()->m_VAO);
    glDrawElements(mesh->GetDrawMode(), static_cast<int>(mesh->indices.size()), GL_UNSIGNED_INT, 0);
    glDepthMask(GL_TRUE);
}


// Etapa 0: desenare in scena, prin camera
void Tema2::RenderColored(Mesh *mesh, const glm::mat4 &modelMatrix,
                          const glm::vec3 &color, bool emissive)
{
    DrawMesh(mesh, modelMatrix, camera->GetViewMatrix(), projectionMatrix, color, emissive);
}


// Etapa 8: bara de durabilitate (HUD), desenata peste scena
void Tema2::RenderHUD()
{
    glm::ivec2 resolution = window->GetResolution();
    glm::mat4 projection = glm::ortho(0.0f, (float)resolution.x, 0.0f, (float)resolution.y);
    glm::mat4 view = glm::mat4(1);

    // Bara: in coltul stanga-sus, 300 x 20 pixeli
    const float barWidth = 300.0f;
    const float barHeight = 20.0f;
    glm::vec3 barPos(20.0f, resolution.y - 40.0f, 0);

    float fraction = glm::clamp(hp, 0.0f, MAX_HP) / MAX_HP;    // intre 0 si 1

    glDisable(GL_DEPTH_TEST);

    // Fundalul: latime fixa
    {
        glm::mat4 model = glm::translate(glm::mat4(1), barPos);
        model = glm::scale(model, glm::vec3(barWidth, barHeight, 1));
        DrawMesh(meshes["rect"], model, view, projection, glm::vec3(0.25f, 0.25f, 0.25f), true);
    }

    // Umplerea: latimea proportionala cu durabilitatea, se scurteaza din dreapta
    {
        glm::mat4 model = glm::translate(glm::mat4(1), barPos);
        model = glm::scale(model, glm::vec3(barWidth * fraction, barHeight, 1));
        DrawMesh(meshes["rect"], model, view, projection, glm::vec3(0.2f, 0.85f, 0.3f), true);
    }

    glEnable(GL_DEPTH_TEST);
}


// Etapa 4 + 5 + A4: input continuu (propulsoare si frana / camera libera)
void Tema2::OnInputUpdate(float deltaTime, int mods)
{
    // Etapa 5: camera libera (C) - click dreapta tinut + WASD/QE, ca in Lab 5; nava sta pe loc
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

    // Etapa 9: nava distrusa nu se mai controleaza
    if (!shipAlive) {
        return;
    }

    // Etapa 4 + A4: controlul navei (cu inertie)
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

    // A4: comenzile (t_f, t_r, t_u) activeaza propulsoarele -> acceleratie, nu deplasare directa.
    // Vectorul comenzilor se normalizeaza daca are lungimea > 1 (ex. W + E), ca acceleratia
    // sa fie aceeasi in orice directie: a = T * (t_f * forward + t_r * right + t_u * up)
    if (glm::length(direction) > 1.0f) {
        direction = glm::normalize(direction);
    }
    glm::vec3 acceleration = direction * SHIP_THRUST;
    shipVelocity += acceleration * deltaTime;           // V <- V + a * dt

    // A4: viteza are o limita maxima (aceeasi in orice directie)
    if (glm::length(shipVelocity) > SHIP_SPEED) {
        shipVelocity = glm::normalize(shipVelocity) * SHIP_SPEED;
    }

    // A4: frana (Space tinut) - in sens opus vitezei, indiferent de orientarea navei.
    // Modulul vitezei scade cu cel mult BRAKE * dt si se opreste la 0 (fara inversare).
    if (window->KeyHold(GLFW_KEY_SPACE)) {
        float speed = glm::length(shipVelocity);
        if (speed > 0) {
            float newSpeed = std::max(0.0f, speed - SHIP_BRAKE * deltaTime);
            shipVelocity = shipVelocity / speed * newSpeed;   // aceeasi directie, modul mai mic
        }
    }

    // Pozitia (P <- P + V * dt) se actualizeaza in Update, ca nava sa alunece si cand
    // tastele sunt eliberate sau camera e libera (C)

    // Etapa 4: rotatie pe OY (yaw) - A spre stanga, D spre dreapta, dependenta de dt
    if (window->KeyHold(GLFW_KEY_A)) shipYaw += SHIP_ROT_SPEED * deltaTime;
    if (window->KeyHold(GLFW_KEY_D)) shipYaw -= SHIP_ROT_SPEED * deltaTime;
}


// Etapa 5 (+ 9): apasari de taste
void Tema2::OnKeyPress(int key, int mods)
{
    // Etapa 9: proiectilul se lanseaza cu click stanga (OnMouseBtnPress).
    // A4: Space a devenit frana (tinuta apasata, in OnInputUpdate).

    // Etapa 9: R -> joc nou, doar in modul spectator
    if (key == GLFW_KEY_R && !shipAlive) {
        ResetGame();
    }

    // Etapa 5: C comuta intre camera navei si camera libera (in spectator ramane libera)
    if (key == GLFW_KEY_C && shipAlive) {
        freeCamera = !freeCamera;
    }
}


// Etapa 0: neutilizat
void Tema2::OnKeyRelease(int key, int mods)
{
}


// Etapa 5: rotirea camerei libere cu mouse-ul
void Tema2::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY)
{
    if (freeCamera && window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
        float sensitivity = 0.002f;
        camera->RotateFirstPerson_OX(-sensitivity * deltaY);
        camera->RotateFirstPerson_OY(-sensitivity * deltaX);
    }
}


// Etapa 9: tragere cu click stanga
void Tema2::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods)
{
    // Etapa 9: click stanga -> proiectil (doar cu nava in viata)
    if (IS_BIT_SET(button, GLFW_MOUSE_BUTTON_LEFT) && shipAlive) {
        FireProjectile();
    }
}


// Etapa 0: neutilizat
void Tema2::OnMouseBtnRelease(int mouseX, int mouseY, int button, int mods)
{
}


// Etapa 0: neutilizat
void Tema2::OnMouseScroll(int mouseX, int mouseY, int offsetX, int offsetY)
{
}


// Etapa 0: proiectia la redimensionarea ferestrei
void Tema2::OnWindowResize(int width, int height)
{
    projectionMatrix = glm::perspective(RADIANS(60), window->props.aspectRatio, 0.1f, 500.0f);
}

# Tema 2 – Space Exploration: plan de realizare

**Termen:** 13 decembrie 2026, 23:59 · **Start plan:** 29 noiembrie 2026 (14 zile)
**Punctaj:** de bază 150p + avansate ≥ 75p = 225p (+ bonus)
**Enunț (rezumat):** https://claude.ai/artifact/K914BrTQhBnbW7Z2d6486Y

---

## 0. Mediul (gata)

| Fișier | Rol |
|---|---|
| `Tema2.h / Tema2.cpp` | Scena principală (`m1::Tema2`), pornită din `src/main.cpp` |
| `camera_tema2.h` | Camera ta din Lab 5, în namespace-ul `tema2` (permisă de enunț) |
| `meshes_tema2.h / .cpp` | Generare mesh-uri în cod. Deja există: `CreateSphere(..., hemisphere)` |
| `shaders/VertexShader.glsl`, `FragmentShader.glsl` | Culoare uniformă `object_color` + difuz de la Soare; `is_emissive` = culoare plină (Soare, HUD) |

- `lab_list.h` include `Tema2.h`; `main.cpp` pornește `m1::Tema2` (înainte era `Tema1`).
- Build: `cd build && cmake .. && make -j8 && ./bin/Debug/GFXFramework`
- Acum se vede: Soarele care se rotește, o planetă demo pe orbită și o semisferă de test.
  Camera de debug: **click dreapta ținut + WASD/QE + mouse**.

**Organizare propusă a codului** (fișiere noi, pe măsură ce le scrii):
`CelestialBody.h`, `Ship.h` (modelul navei + transformarea), `Asteroid.h`, `Projectile.h`,
`Collision.h` (sferă–sferă + separare). Păstrează `Tema2.cpp` doar pentru orchestrare (update + render).

---

## Etapa 1 – Primitive generate în cod (ziua 1)
- [x] Sferă „glob” (paralele × meridiane) și semisferă θ ∈ [0, π/2]
- [x] `CreateBox` – paralelipiped (24 de vârfuri ca să aibă normale corecte pe fețe)
- [x] `CreateCone` – vârf + cerc de bază + disc de bază
- [x] `CreateTriangularPrism` – 2 triunghiuri + 3 fețe dreptunghiulare
- [x] `CreateRect` – dreptunghi 2D pentru bara de viață

**Verificare:** desenează fiecare primitivă separat în scenă și verifică forma din mai multe unghiuri.

## Etapa 2 – Sistemul solar (zilele 1–2)
- [x] `struct CelestialBody { radius, color, orbitRadius, orbitSpeed, angle, spinSpeed, parent }`
- [x] Soare în (0,0,0), mai mare decât orice planetă, culoare distinctă, rotit pe OY
- [x] ≥ 5 planete: culori + dimensiuni diferite, orbite circulare în planul XOZ
- [x] ≥ 1 satelit pe planetă; poziția = poziția curentă a planetei + orbita proprie
- [x] Unghiurile cresc cu `viteză * deltaTime`
- [x] Spațiu suficient între orbite (de exemplu raze 20, 32, 45, 58, 72; harta are ±100)
- [x] Funcție `glm::vec3 WorldPos(body)` – va fi refolosită la coliziuni

## Etapa 3 – Modelul navei (ziua 3)
- [x] 6 primitive: corp (box), cockpit (semisferă deasupra), 2 conuri în spate cu baza spre spate, 2 prisme ca aripi
- [x] 4 culori distincte (corp / cockpit / propulsoare / aripi)
- [x] Fiecare piesă are o matrice locală fixă (S, R, T); `model = shipMatrix * localPart`
- [x] `Ship::Render(shipMatrix)` refolosit și pentru navele autonome (gata ca funcție; apelată pentru ele în Etapa 6)
- [x] Alege raza sferei de coliziune a navei (să cuprindă toate piesele)

## Etapa 4 – Controlul navei (ziua 4)
- [x] Stare: `position`, `yaw`; `forward = (sin yaw, 0, cos yaw)` (sau după convenția ta), `right = cross(forward, OY)`
- [x] W/S → ±forward, Q/E → ±right, Shift/Z → ±OY global
- [x] Însumează direcțiile, **normalizează** vectorul, apoi `pos += dir * vMax * dt` (viteza nu depinde de direcție)
- [x] A/D → yaw ± `vRot * dt` în jurul OY
- [x] Mișcare doar cât timp tasta e ținută (fără inerție la nivelul de bază)
- [x] Scoate camera de debug de pe WASD (mut-o pe alte taste sau doar în spectator) – camera liberă doar după tasta C

## Etapa 5 – Camera third-person (ziua 4)
- [x] În fiecare cadru: `camera->Set(pos - forward*d + up*h, pos + forward*k, OY)`
- [x] Nava rămâne vizibilă în partea de jos a ecranului și în viraje
- [x] Mod spectator: camera first-person liberă (deja există în Lab 5) – gata (tasta C, `freeCamera`); se activează automat la distrugere în Etapa 9

## Etapa 6 – Asteroizi și nave autonome (ziua 5)
- [x] ≥ 10 asteroizi: poziție + vector V aleatorii, dimensiuni și culori diferite (același mesh e ok)
- [x] Mișcare `pos += V * dt`; la limitele ±100 inversezi componenta care a ieșit (spre interior)
- [x] ≥ 3 nave autonome: zbor în linie dreaptă la y constant, ricoșeu la margini
- [x] Orientare: `yaw = atan2(V.x, V.z)` și rotație pe OY ca să privească în direcția de zbor
- [ ] (Opțional) o navă care patrulează circular în jurul unei planete

## Etapa 7 – Coliziuni (zilele 6–7)
- [x] Fiecare obiect are `center + radius`; contact: `distance(c1, c2) <= r1 + r2`
- [x] Perechi verificate: navă↔{soare, planete, sateliți, asteroizi, nave autonome};
      asteroid↔{corpuri cerești, nave, alți asteroizi}; proiectil↔{asteroizi, nave autonome, corpuri cerești} (proiectilele: în Etapa 9)
- [x] Separare: `overlap = r1 + r2 - d`; împinge pe direcția `normalize(c1 - c2)`
  - două obiecte mobile → fiecare câte `overlap / 2`, în sensuri opuse
  - față de un corp ceresc → se mișcă doar nava sau asteroidul
- [x] (Recomandat) la asteroizi reflectă și viteza pe normală, ca să nu rămână lipiți
- [x] Inelele planetare (dacă le pui) nu au coliziune

## Etapa 8 – Durabilitate + HUD (ziua 8)
- [x] `hp = 100`; penalizări: navă −5, asteroid −10, planetă/satelit −15, Soare −20
- [x] **O singură pierdere per contact:** păstrează un `std::set` cu ID-urile obiectelor atinse în cadrul anterior; scazi hp doar la intrarea în contact
- [x] Bară HUD: fundal cu lățime fixă + umplere `width * hp/100`, ancorată la stânga (se scurtează din dreapta)
  - desenezi cu proiecție ortografică + view identitate, cu depth test oprit
- [x] Se actualizează la impact și revine la 100 la restart (revenirea la 100: în `ResetGame`, Etapa 9)

## Etapa 9 – Proiectile, distrugere, spectator (zilele 9–10)
- [x] Space (și click stânga, pentru siguranță) → proiectil în fața navei, **în afara** sferei ei de coliziune
- [x] Direcția se fixează la lansare; mișcare uniformă; dispare la primul impact sau la distanța maximă
- [x] Corpurile cerești absorb proiectilul
- [x] Asteroid sau navă lovită → `dying = true`, scalare de la 1 la 0 în 0.5 s; nu mai participă la coliziuni, nava nu mai e pilotată; apoi e eliminată complet
- [x] hp ≤ 0 → nava dispare, se intră în modul spectator (camera liberă first-person)
- [x] R în spectator → reset complet: nava nouă într-un loc liber (testat cu coliziuni), hp = 100

## Etapa 10 – Cerințe avansate (≥ 75p, zilele 11–12)
Enunțul de bază amintește doar **A2** (asteroizi cu contur neregulat) și **A4** (inerție + frânare).
Citește lista completă de pe OCW și alege variante care împreună dau ≥ 75p și refolosesc ce ai deja.
De preferat cele care extind direct codul existent (A4 modifică doar Etapa 4, A2 doar generarea mesh-ului).

| Cerință | Punctaj | Ales? |
|---|---|---|
| A4 – inerție + frânare | 15 | [x] gata (Space = frână, tragerea doar cu click stânga) |
| A8 – inel planetar | 10 | [x] gata (pe planeta 2, `CreateRing` cu GL_TRIANGLE_STRIP) |
| A6 – particule la distrugerea asteroizilor | 15 | [x] gata (16 cuburi din punctul de impact, viață 0.6–1.2 s) |
| A7 – fundal sferic cu gradient | 15 | [x] gata (SkyShader, sfera R=400 centrata in camera, depth mask oprit) |
| A1 – planete colorate cu noise | 20 | renunțat (greu de explicat la prezentare; nu e necesar pentru nota țintă) |
| A2 – asteroizi deformați (rezervă / bonus) | 20 | [ ] |

## Etapa 11 – Finisare și predare (zilele 13–14)
- [ ] Trece prin checklist-ul de mai jos
- [ ] Toate mișcările depind de `dt` (testează cu vSync oprit)
- [ ] Clarifică pe forum Space vs. click stânga (sau păstrează-le pe amândouă)
- [ ] README scurt: comenzi + cerințele avansate implementate
- [ ] Arhivă conform regulamentului: https://ocw.cs.pub.ro/courses/egc/teme/regulament

---

## Checklist final (cerințe de bază)
- [ ] Soare rotit pe OY, fix în origine
- [ ] ≥ 5 planete cu orbite circulare (XOZ), culori/dimensiuni diferite
- [ ] ≥ 1 satelit pe fiecare planetă
- [ ] Navă din 6 primitive, 4 culori, semisferă generată în cod
- [ ] Control WASD/QE/Shift/Z, dependent de Δt, viteză maximă independentă de direcție
- [ ] Cameră third-person proprie
- [ ] ≥ 10 asteroizi cu V aleator și ricoșeu la margini
- [ ] ≥ 3 nave autonome orientate pe direcția de zbor
- [ ] Coliziuni sferă–sferă + separare
- [ ] Durabilitate 100 + penalizări, o singură pierdere per contact
- [ ] Bară de durabilitate
- [ ] Proiectile + animație de dispariție
- [ ] Mod spectator + restart cu R

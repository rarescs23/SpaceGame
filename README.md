# Tema 2 – Space Exploration

Joc 3D de explorare a unui sistem solar, implementat în OpenGL și C++ peste gfx-framework.
Scena este `m1::Tema2`, din folderul `src/lab_m1/Tema2`.

## Compilare și rulare

Proiectul se compilează ca orice laborator din framework. În `main.cpp` pornește deja `m1::Tema2`.

- **Visual Studio:** se deschide soluția generată de CMake în `build/` și se rulează proiectul `GFXFramework`.
- **CMake din linia de comandă:**
  ```
  mkdir build && cd build
  cmake ..
  cmake --build .
  ```
  Executabilul se află în `build/bin/Debug/`.

Shaderele temei sunt în `src/lab_m1/Tema2/shaders` și se încarcă cu `PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "Tema2", "shaders", ...)`.

## Comenzi

### Nava jucătorului

| Tastă | Acțiune |
|---|---|
| `W` / `S` | propulsie înainte / înapoi |
| `Q` / `E` | propulsie spre stânga / dreapta |
| `Left Shift` / `Z` | propulsie în sus / în jos |
| `A` / `D` | rotire a navei spre stânga / dreapta (yaw, pe OY) |
| `Space` (ținut) | frână |
| click stânga | lansează un proiectil |
| `C` | comută între camera care urmărește nava și camera liberă |

**Space este frână, nu tragere** (cerința avansată A4). Tragerea se face doar cu click stânga.

### Camera liberă și modul spectator

| Tastă | Acțiune |
|---|---|
| click dreapta ținut + `W` `A` `S` `D` | deplasarea camerei |
| click dreapta ținut + `Q` / `E` | camera în jos / în sus |
| click dreapta ținut + mișcare mouse | rotirea camerei |
| `R` | joc nou (doar în modul spectator, după distrugerea navei) |

## Cerințe implementate

### Cerințe de bază (150p)
- Soarele, fix în origine și rotit pe OY; **5 planete** pe orbite circulare în planul XOZ, cu dimensiuni și culori diferite, fiecare cu **un satelit**.
- Primitivele generate în cod: sferă, semisferă, cub, con, prismă triunghiulară și dreptunghi.
- Nava jucătorului, construită din aceste primitive, cu botul pe +Z și sfera de coliziune de rază 2.1.
- Controlul navei și camera third-person, care o urmărește din spate și de deasupra.
- **12 asteroizi** și **3 nave autonome**, cu mișcare rectilinie, care se întorc la limitele hărții (±100 pe fiecare axă).
- Coliziuni sferă–sferă, cu separarea obiectelor: navă ↔ corpuri cerești, asteroizi și nave autonome; asteroizi ↔ corpuri cerești, asteroizi și nave autonome.
- Durabilitatea navei: 100, scade o singură dată la începutul fiecărui contact, afișată printr-o bară în colțul din stânga-sus.
  - Soarele: −20, planetele și sateliții: −15, asteroizii: −10, navele autonome: −5.
- Proiectilele: zboară în linie dreaptă și dispar la primul impact sau după 150 de unități. Asteroizii și navele autonome lovite se micșorează și dispar în 0.5 s.
- La durabilitate 0, nava dispare și se trece în **modul spectator**, cu camera liberă; `R` pornește un joc nou.

### Cerințe avansate (55p)

| Cerință | Punctaj | Pe scurt |
|---|---|---|
| **A4** – accelerație, inerție și frânare | 15p | Propulsoarele schimbă viteza (`V += a·dt`), nava își păstrează viteza fără taste apăsate, viteza maximă e 20, iar `Space` frânează până la 0 fără să inverseze sensul. La impact, nava ricoșează. |
| **A6** – particule la distrugerea asteroizilor | 15p | 16 fragmente cubice, în culoarea asteroidului, pornesc din punctul de impact în direcții aleatoare, se micșorează și dispar după 0.6–1.2 s. |
| **A7** – fundal sferic cu gradient | 15p | O sferă de rază 400, centrată în cameră și desenată prima, fără scriere în depth buffer. Shaderul `SkyShader` amestecă trei culori după direcția de privire (`D.y`). |
| **A8** – inel planetar | 10p | Un mesh generat procedural și desenat cu `GL_TRIANGLE_STRIP`, pe a doua planetă de lângă Soare. Urmează planeta pe orbită și e vizibil din ambele părți. |

## Cum se testează

1. **Sistemul solar:** la pornire, camera e în spatele navei, cu fața spre Soare. Planetele se mișcă pe orbite, iar sateliții le urmează. A doua planetă de lângă Soare are inel.
2. **Inerția și frâna (A4):** ții `W` câteva secunde, apoi îi dai drumul: nava continuă să alunece. Virezi cu `A` / `D`: botul se întoarce, dar nava merge tot în direcția veche. Ții `Space`: nava încetinește până se oprește și nu pornește înapoi.
3. **Coliziunile și durabilitatea:** intri într-o planetă sau într-un asteroid. Nava ricoșează, bara de durabilitate scade o singură dată pe contact, iar obiectele nu rămân unele în altele.
4. **Proiectilele și particulele (A6):** tragi cu click stânga într-un asteroid. Dispare, iar din punctul de impact se împrăștie fragmente colorate. Tras într-o planetă sau în Soare, proiectilul dispare.
5. **Fundalul (A7):** apeși `C`, apoi ții click dreapta și miști mouse-ul în sus și în jos. Fundalul trece de la aproape negru (jos) la albastru-violet (orizont) și mov (sus).
6. **Modul spectator:** golești bara lovindu-te de obiecte. Nava dispare, camera devine liberă, iar `R` pornește un joc nou, cu bara plină și nava într-un loc liber.

## Fișiere

| Fișier | Conținut |
|---|---|
| `Tema2.h` / `Tema2.cpp` | scena: inițializare, actualizare, coliziuni, desenare, input |
| `meshes_tema2.h` / `meshes_tema2.cpp` | primitivele generate în cod și inelul planetar |
| `camera_tema2.h` | camera proprie (din Laboratorul 5) |
| `CelestialBody.h` | structura pentru Soare, planete și sateliți |
| `MovingObjects.h` | asteroizi, nave autonome, proiectile, particule |
| `shaders/VertexShader.glsl`, `shaders/FragmentShader.glsl` | culoare uniformă și iluminare difuză de la Soare |
| `shaders/SkyVertexShader.glsl`, `shaders/SkyFragmentShader.glsl` | fundalul cu gradient (A7) |

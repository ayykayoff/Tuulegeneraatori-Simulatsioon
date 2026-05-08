# Tuulegeneraatori töö simulatsioon

See projekt on loodud Tallinna Tehnikaülikooli aine **IXX1530 Arvutisüsteemide projekt** raames.

Rakendus on C++ ja OpenGL põhine 3D tuulegeneraatori simulatsioon, mis visualiseerib tuulegeneraatori tööd lihtsustatud füüsikamudeli abil. Programmis saab muuta tuule kiirust ja suunda, jälgida gondli yaw-liikumist, rootori pöörlemist, labade pitch-nurka, generaatori kiirust, võimsuse muutust ning rootori taga tekkivat wake-ala osakeste süsteemi abil.

Projekt ei ole täpne tööstuslik tuulegeneraatori arvutusmudel. Eesmärk on demonstreerida reaalajas 3D visualiseerimist, kasutajaliidest, lihtsustatud füüsikat ja tuulevoolu visuaalset kujutamist.

## Põhifunktsioonid

- 3D tuulegeneraatori mudeli kuvamine OpenGL abil
- Gondli yaw-liikumine tuule suuna poole
- Rootori pöörlemine inertsimudeli põhjal
- Kollektiivne laba pitch-liikumine
- Lihtsustatud võimsuse ja generaatori RPM-i arvutamine
- ImGui kasutajaliides simulatsiooni parameetrite muutmiseks
- Osakeste süsteem tuule sissevoolu ja rootori taga tekkiva wake-ala visualiseerimiseks
- Skybox, valgustus ja shaderipõhine renderdamine

## Kasutatud tehnoloogiad

- C++
- OpenGL
- GLFW
- GLAD
- GLM
- Dear ImGui
- GLSL shaderid
- CMake
- Visual Studio 2022

## Projekti struktuur

```text
.
├── CMakeLists.txt
├── README.md
├── .gitignore
├── Tuulegeneraator.sln
│
└── Tuulegeneraator/
    ├── *.cpp
    ├── *.h
    ├── *.vert
    ├── *.frag
    ├── *.geom
    ├── *.png / *.jpg / *.jpeg
    ├── models/
    ├── Libraries/
    │   ├── include/
    │   └── lib/
    │       └── glfw3.lib
    └── third_party/
        └── imgui/
```

## Oluline märkus Visual Studio kohta

Projekti saab avada ja redigeerida Visual Studio 2022 kaudu. Visual Studio on mugav koodi kirjutamiseks, failide vaatamiseks ja projekti redigeerimiseks.

Samas ei pruugi tavaline `.sln` või `.vcxproj` build teises arvutis kohe töötada, sest Visual Studio projektifailid võivad sõltuda lokaalselt seadistatud include-path’idest, library-path’idest ja linker-seadetest. Need seadistused ei pruugi teise arvutisse Gitiga korrektselt kaasa tulla.

Selleks on projekti lisatud `CMakeLists.txt`, mille abil saab projekti buildida käsurealt ehk terminalist. Soovitatav buildimisviis on **CMake**.

## Build juhend CMake abil

### Nõuded

Enne projekti buildimist peab arvutis olema:

- Windows 10 või Windows 11
- Visual Studio 2022
- Visual Studio workload: **Desktop development with C++**
- CMake 3.20 või uuem
- OpenGL-i toetav graafikakaart

Projekt kasutab lokaalselt lisatud teeke. Enne buildimist kontrolli, et olemas oleksid järgmised kaustad ja failid:

```text
Tuulegeneraator/
├── Libraries/
│   ├── include/
│   └── lib/glfw3.lib
├── third_party/imgui/
├── models/
├── *.cpp
├── *.h
├── *.vert
├── *.frag
├── *.geom
├── *.png / *.jpg / *.jpeg
└── ...
```

## Buildimine käsurealt

1. Klooni repo:

```bash
git clone https://github.com/ayykayoff/Tuulegeneraatori-Simulatsioon.git
cd Tuulegeneraatori-Simulatsioon
```

2. Loo CMake build-kaust:

```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
```

3. Buildi Debug versioon:

```bash
cmake --build build --config Debug
```

Või Release versioon:

```bash
cmake --build build --config Release
```

4. Käivita programm.

Debug:

```bash
.\build\Debug\Tuulegeneraator.exe
```

Release:

```bash
.\build\Release\Tuulegeneraator.exe
```

## Buildimine Visual Studio 2022 kaudu CMake projektina

1. Ava **Visual Studio 2022**.
2. Vali **File → Open → Folder...**
3. Vali repo root-kaust, kus asub `CMakeLists.txt`.
4. Visual Studio tuvastab CMake projekti automaatselt.
5. Vali konfiguratsiooniks **x64-Debug** või **x64-Release**.
6. Buildi projekt käsuga **Build → Build All**.
7. Käivita target **Tuulegeneraator**.

See viis kasutab `CMakeLists.txt` faili, mitte käsitsi seadistatud Visual Studio linker/include-path väärtusi.

## Kui projekt ei käivitu

Kui CMake build õnnestub, aga programm ei käivitu või annab shader/resource errori, kontrolli järgmist:

- Kas `Tuulegeneraator/models/` kaust on olemas.
- Kas shaderid (`.vert`, `.frag`, `.geom`) asuvad `Tuulegeneraator/` kaustas.
- Kas tekstuurid ja skybox pildid (`.png`, `.jpg`, `.jpeg`) asuvad `Tuulegeneraator/` kaustas.
- Kas `Tuulegeneraator/Libraries/lib/glfw3.lib` on olemas.
- Kas `Tuulegeneraator/Libraries/include/` sisaldab vajalikke header-faile.
- Kas `Tuulegeneraator/third_party/imgui/` sisaldab ImGui lähtekoodi.
- Kas builditakse **x64** konfiguratsiooniga, mitte x86.
- Kas graafikakaardi draiver toetab kasutatud OpenGL versiooni.

CMake kopeerib pärast buildimist mudelid, shaderid ja pildifailid automaatselt `.exe` kausta. Kui mõni fail puudub, tuleb kontrollida, kas see fail on olemas algses `Tuulegeneraator/` kaustas.

## Märkus CMake kohta

Praegune CMake konfiguratsioon on mõeldud eelkõige Windowsi ja Visual Studio 2022 jaoks, sest projekt lingib otse lokaalse `glfw3.lib` failiga.

Linuxi või macOS-i jaoks oleks vaja CMake konfiguratsiooni hiljem täiendada, näiteks GLFW leidmise ja linkimise osa muuta platvormist sõltumatuks.

## Simulatsiooni piirangud

Simulatsioon kasutab lihtsustatud füüsikamudelit. Programmis ei arvutata täpset BEM-põhist aerodünaamikat, labaelementide tõste- ja takistusjõude ega generaatori tegelikku elektrilist mudelit.

Mudeli eesmärk on näidata, kuidas tuule suund, gondli yaw, rootori inerts, laba pitch ja osakeste süsteem saavad reaalajas simulatsioonis koos töötada.

## Repository notes

Build-kaustu ei ole vaja reposse lisada. Kaustad nagu `build/`, `x64/`, `.vs/`, `Debug/` ja `Release/` tekivad buildimise käigus automaatselt ning peaksid olema `.gitignore` failis.

## License

This project is licensed under the MIT License. See the `LICENSE` file for details.

Third-party libraries and assets used in this project remain under their own licenses.

## Autor

Aimar Kamm  
Tallinna Tehnikaülikool  
IXX1530 Arvutisüsteemide projekt  
2026

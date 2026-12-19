# Tuulegeneraatori töö simulatsiooni- ja seiresüsteem

Tuule kiirust ja suunda saab muuta töötavas 3D-simulatsioonis. Rakendus näitab, kuidas gondel tuulde pöördub, labade kaldenurk muutub ja rootor kiirust kogub. Graafikule jõuab generaatori arvutatud elektrivõimsus. Käivitumisel sõltub see rootori tegelikust nurkkiirusest ja generaatori koormusmomendist.

Projekt sai alguse Tallinna Tehnikaülikooli õppeaines **IXX1530 Arvutisüsteemide projekt**. Bakalaureusetöö käigus lisandusid labaelementide ja impulsi meetodil (BEM) põhinev aerodünaamikamudel, seadistatav jõuülekanne ning katsed juhtimise ja väljundvõimsuse kontrollimiseks.

## Koostamine ja käivitamine Windowsis

Vaja on 64-bitist Windowsi, Visual Studio 2022 töökoormust **Desktop development with C++** (MSVC v143 ja Windows SDK), CMake’i versiooni 3.21 või uuemat ning OpenGL 3.3 Core’i toetavat graafikadraiverit. CMake koostab GLFW 3.4 koos rakendusega kaasasolevast lähtekoodist. Pythoni ega XFOIL-i paigaldamine pole simulaatori käivitamiseks vajalik.

Kui Git on paigaldatud, klooni projekt PowerShellis.

```powershell
git clone https://github.com/ayykayoff/Tuulegeneraatori-Simulatsioon.git
Set-Location .\Tuulegeneraatori-Simulatsioon
```

Kui laadisid GitHubist ZIP-faili, paki see lahti ja ava PowerShell kaustas, kus asuvad `CMakeLists.txt` ja alamkaust `Tuulegeneraator`. Järgmised käsud sobivad mõlemal juhul.

```powershell
cmake -S . -B build-vs2022 -G "Visual Studio 17 2022" -A x64
cmake --build build-vs2022 --config Release --target Tuulegeneraator --parallel
Push-Location .\build-vs2022\Release
try {
    .\Tuulegeneraator.exe
}
finally {
    Pop-Location
}
```

Visual Studios töötamiseks ava pärast konfigureerimist `build-vs2022\Tuulegeneraator.sln`. Vali **Release**, **x64** ja käivitusprojekt **Tuulegeneraator**. CMake määrab siluri töökataloogiks käivitatava faili kausta.

CMake kopeerib 3D-mudeli, tekstuurid ja varjutajad rakenduse kõrvale. Pärast nende muutmist käivita koostamiskäsk uuesti. Teise arvutisse viimisel kopeeri kogu `Release`-kaust.

## Esimene katse

1. Vali aknas **Wind Turbine** tuule kiiruseks 20 m/s ja vajuta **Reset rotor**. Jälgi pöörlemissagedust, labade kaldenurka ja elektrivõimsust.
2. Ava **Generator and gearbox**. Muuda välja **Power limit** väärtust 100 protsendilt 80 protsendile. Vaikimisi on generaatori nimivõimsus 3000 kW, seega langeb lubatud väljundvõimsus 2400 kW-ni. Tegelik võimsus sõltub ka tööpunktist.
3. Muuda tuule suunda 60° võrra ja jälgi gondli pöördumist. Arvutuses kasutatakse rootori telje suunalist tuulekiirust.
4. Ava **BEM laboratory** ja lülita sisse **Enable laboratory preview**. Üksikute labaelementide koormusi saab uurida põhisimulatsiooni seadeid muutmata.

## Arvutusmudeli ulatus

Mudel kasutab 17 labaelementi ja kaheksat profiilitabelit. Arvutuslaba geomeetria pärineb NREL-i 5 MW võrdlustuulikust ja on skaleeritud rootori raadiusele 45 m. 3D-mudeli kuju ja arvutuslaba geomeetria erinevad. Osakesed kujutavad keerisjälge ega mõjuta arvutatavaid jõude. Mudel on mõeldud õppimiseks ja juhtimisvõtete võrdlemiseks. V90 tehase võimsuskõver on võrdlusandmestik.

## Kaamera juhtimine

| Klahv või hiir | Tegevus |
| --- | --- |
| W, A, S, D | Liikumine edasi, vasakule, tagasi ja paremale |
| Tühik ja vasak Ctrl | Liikumine üles ja alla |
| Vasak Shift | Kiirem liikumine |
| Vasak hiirenupp ja hiire liigutamine | Vaatesuuna muutmine |

## Katsed ja tulemuste salvestamine

Katseid saab käivitada ilma graafikaaknata. Käivita järgmised käsud projekti juurkaustas. Eelnev graafilise rakenduse koostamine ei ole vajalik.

```powershell
cmake -S . -B build-physics -G "Visual Studio 17 2022" -A x64 -DBUILD_SIMULATOR=OFF
cmake --build build-physics --config Release --parallel
ctest --test-dir build-physics -C Release --output-on-failure
cmd.exe /c ".\build-physics\Release\experiment.exe > runs.csv"
```

- `bem_loads` kontrollib profiiliandmeid, labaelementide koormusi ning kogu rootori momenti ja telgjõudu 21 tööpunktis.
- `turbine_controls` kontrollib muu hulgas käivitumist, generaatori koormust, gondli pöördumist ja võimsusgraafiku sõltumatust kaadrisagedusest.
- `experiment` väljastab katseandmed CSV-vormingus. Viimane käsk kirjutab samas kaustas oleva varasema faili `runs.csv` üle.

**Käivitumise kontroll.** Vali failis `runs.csv` read, kus `test` on `start` ja `inertia` on `28350000`. Tuule kiirus on 20 m/s. Alghetkel on rootor paigal ja elektrivõimsus null. Otsi esimene rida, millel `power_kw` on vähemalt 2970. Vastav `time_s` näitab, kui kaua kulus 99% nimivõimsuse saavutamiseks. Vaikeseadetega saadi 97,2 s. Veerg `shaft_kw` näitab võlli mehaanilist võimsust.

## Linux

Graafilise rakenduse jaoks on vaja töölauakeskkonda, OpenGL 3.3 draiverit, C++17 kompilaatorit, CMake’i ja GLFW arendusteeki. Debianis või Ubuntus saab paigaldada koostamiseks vajalikud paketid järgmise käsuga.

```sh
sudo apt install build-essential cmake libglfw3-dev
```

Käivita järgmised käsud projekti juurkaustas.

```sh
cmake -S . -B build-linux -DCMAKE_BUILD_TYPE=Release
cmake --build build-linux --parallel
ctest --test-dir build-linux --output-on-failure
(cd build-linux && ./Tuulegeneraator)
```

Serveris, kus graafikaakent ei ole, saab teha samad katsed ilma GLFW-ta.

```sh
cmake -S . -B build-physics -DBUILD_SIMULATOR=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-physics --parallel
ctest --test-dir build-physics --output-on-failure
./build-physics/experiment > runs.csv
```

## Lähtekood ja andmed

| Fail või kaust | Otstarve |
| --- | --- |
| `Tuulegeneraator/main.cpp` | Programmi põhitsükkel, stseeni uuendamine ja joonistamine |
| `Tuulegeneraator/TurbinePhysics.cpp` | Rootori, labade, gondli ja generaatori arvutused |
| `Tuulegeneraator/BemRotor.cpp` | Labaelementide koormuste, pöördemomendi ja telgjõu arvutus |
| `Tuulegeneraator/BemData.h` | Arvutuses kasutatavad profiilide polaarid ja laba geomeetria |
| `tools/bem/data/` | Geomeetria ja polaarid CSV-vormingus ning lähteandmete päritolu |
| `Tuulegeneraator/Interface.cpp` | Seadistused ja näitude kuvamine |
| `Tuulegeneraator/WakeParticles.cpp` | Õhuvoolu ja keerisjälje kujutamine |
| `Tuulegeneraator/models/turbine/` | Failid `turbine.gltf`, `turbine.bin` ja mudeli ressursid |
| `Tuulegeneraator/Libraries/` | GLAD-i, GLFW, GLM-i ja teiste teekide päisefailid |
| `Tuulegeneraator/third_party/glfw/` | GLFW 3.4 lähtekood akna ja sisendseadmete haldamiseks |
| `Tuulegeneraator/third_party/imgui/` | Dear ImGui ja selle GLFW ning OpenGL-i taustamoodulid |

## Kui rakendus ei käivitu

- Kui CMake ei leia Visual Studio generaatorit, kontrolli käsuga `cmake --help` saadaolevaid generaatoreid ja veendu, et Visual Studio Installeris on C++ tööriistad valitud.
- Kui oled kasutanud sama koostamiskausta teises arvutis või teise generaatoriga, vali uus kaustanimi ja kasuta seda kõigis käskudes.
- Kui mudel või tekstuurid puuduvad, kontrolli töökataloogi. Käivitatava faili kõrval peavad olema muu hulgas `default.vert`, `default.frag`, `models/turbine/turbine.gltf` ja `models/turbine/turbine.bin`.
- Kui GLFW ei suuda akent luua, kontrolli OpenGL-i tuge ja graafikadraiverit. Graafikata keskkonnas vali `-DBUILD_SIMULATOR=OFF`.

## Autor ja litsents

Aimar Kamm · Tallinna Tehnikaülikool · 2026

Projekti lähtekoodi kasutustingimused on failis [LICENSE](LICENSE). Kolmandate osapoolte teekidele ja varadele kehtivad nende litsentsid. Kaasas on [GLFW 3.4 litsents](Tuulegeneraator/third_party/glfw/LICENSE.md) ja [Dear ImGui litsents](Tuulegeneraator/third_party/imgui/LICENSE.txt).

Arvutuslaba [lähteandmed](tools/bem/data/ALLIKAD.txt) pärinevad OpenFASTi võrdlusmudelist. Nendega on kaasas [litsents](tools/bem/data/LICENSE).

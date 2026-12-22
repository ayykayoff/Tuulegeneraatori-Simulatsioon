# Tuulegeneraatori simulatsiooni katseandmed

Siit leiab bakalaureusetöö „Tuulegeneraatori töö simulatsiooni- ja seiresüsteemi arendus“ lähtefailid, arvutustulemused ja katsete kordamise juhised (lisa 2). [Projekti README](../README.md) kirjeldab simulaatori ja katseprogrammide koostamist.

## Salvestatud tulemuste kontroll

Ava PowerShell **projekti juurkaustas**, kus asuvad `CMakeLists.txt` ja kaust `katseandmed`. Järgmine käsk kasutab ainult Python 3 standardteeki.

```powershell
py -3 katseandmed/kontroll.py
```

Linuxis kasuta käsku `python3 katseandmed/kontroll.py`. Kui oled juba kaustas `katseandmed`, käivita vastavalt `py -3 kontroll.py` või `python3 kontroll.py`.

[Kontrollskript](kontroll.py) loeb salvestatud faile ja jätab need muutmata. Tulemusi saab võrrelda järgmiste väärtustega.

| Koht töös | Mida skript kontrollib | Tulemus |
| --- | --- | --- |
| Tabel 3 | XFOIL-i polaarid viie paneelijaotuse korral | Kui N = 120, koondus 12 punkti 13-st. Teiste jaotuste korral koondusid kõik 13 punkti. |
| Tabel 9 | BEM-i ja CCBlade’i suurim suhteline erinevus 21 tööpunktis | Pöördemomendil 0,000212% ja telgjõul 0,000736% |
| Tabel 10 ja joonis 8 | Aeg 99% nimivõimsuseni tuule kiirusel 20 m/s | Poole lähteinertsiga 48,7 s, lähteinertsiga 97,2 s ja kahekordse lähteinertsiga 196,5 s |
| Tabel 12 ja joonis 11 | Erinevus Vestas V90 võimsuskõverast kiirustel 4–24 m/s | Keskmine absoluutne erinevus 49,7 kW ja ruutkeskmine erinevus 115,2 kW |

## Jooniste ja tabelite lähtefailid

| Koht töös | Failid | Andmed või valik |
| --- | --- | --- |
| Joonis 1 ja alapeatükk 1.1 | [turbine.blend](Blender/turbine.blend), [blade_model.blend](Blender/blade_model.blend), [eksporditud mudel](../Tuulegeneraator/models/turbine/) | Blenderi koostemudel, üksik laba ja simulaatoris kuvatav glTF-mudel |
| Tabelid 1 ja 2 ning joonis 2 | [mesh.csv](profiilid/mesh.csv), [ring05.dat](profiilid/ring05.dat), [kõik profiilid](profiilid/) | 11 ristlõike mõõtmed ja üheksa mitteümara lõike normeeritud koordinaadid |
| Tabel 3 ja joonis 3 | [xfoil.csv](tulemused/xfoil.csv), [XFOIL-i failid](xfoil/) | Lõike 5 polaarid kohtumisnurkadel 0°–12° |
| Joonis 4 ja tabel 13 (lisa 3) | [mesh.csv](profiilid/mesh.csv), [stations.csv](../tools/bem/data/stations.csv) | Graafilise laba ja arvutuslaba kõõlu pikkus ning keerdnurk. Tabeli 13 jaoks kasuta veerge `r_app_m`, `chord_app_m`, `twist_deg` ja `profile`. Elemendi laius on `width_ref_m × 45/63`. |
| Joonis 6 | [element.csv](tulemused/element.csv) | 17 elemendi kohtumisnurgad ja momendid, kui raadius on 45 m, tuule kiirus 8 m/s, λ = 7,55 ja β = 0° |
| Joonis 7 | [runs.csv](tulemused/runs.csv) | Taaskäivitamine tuule kiirusel 23 m/s. Vali `test = restart` ja `time_s ≤ 60`. |
| Tabel 9 | [bem.csv](tulemused/bem.csv), [cc.csv](tulemused/cc.csv) | BEM-i ja CCBlade’i võrdlus 63 m raadiusega rootoril |
| Tabel 10 ja joonis 8 | [runs.csv](tulemused/runs.csv) | Vali `test = start`. Tabelis on `inertia = 28350000`, joonisel kõik kolm inertsimomenti. |
| Tabel 11 | [runs.csv](tulemused/runs.csv) | Esimese ajasammu koormused eri suunavigade korral. Vali `test = projection` ja `time_s = 0.01`. |
| Joonis 9 | [runs.csv](tulemused/runs.csv) | Gondli pöördumine pärast tuule suuna muutust 60° võrra. Vali `test = turn` ja `time_s ≤ 135`. |
| Joonis 10 | [runs.csv](tulemused/runs.csv) | Tuule kiiruse muutus 8 m/s-lt 24 m/s-ni. Vali `test = gust` ja `time_s ≤ 45`. |
| Alapeatükk 4.5 | [runs.csv](tulemused/runs.csv) | Seiskamine ja taaskäivitamine (`stop`, `hold`, `restart`) ning generaatori koormuse piiramine (`load`) |
| Tabel 12 ja joonis 11 | [v90_comparison.csv](tulemused/v90_comparison.csv) | Simulatsiooni elektrivõimsus 600. sekundil ja V90 tootjaandmed 21 tööpunktis |
| Alapeatükk 4.6 | [baseline.csv](tulemused/baseline.csv), [main.csv](tulemused/main.csv), [timing.csv](tulemused/timing.csv) | Varasema ja täiendatud mudeli võrdlus ning pikendatud katsed tuule kiirustel 4, 8 ja 12 m/s |

CSV-failides eraldab veerge koma ja kümnendkohti punkt. Failis [runs.csv](tulemused/runs.csv) on 15 930 andmerida. Veerg `test` tähistab katselõiku ja `time_s` aega sekundites selle lõigu algusest. Arvutussamm on 0,01 s. Salvestussagedus sõltub katsest.

Enne tuule suuna muutmist töötab tuulik 600 s ühtlases tuules (`aligned`). Seejärel algab gondli pöördumine (`turn`). Tuuleiili katses näitab `brake_knm` pidurdusmomenti ühikutes kN·m ja `shutdown` seiskamiskaitse olekut. Katses `load` on võimsuspiirid järjest 100%, 80% ja 50% nimivõimsusest.

## Käivitumine ja taaskäivitumine

Generaatori nimivõimsus on 3000 kW. Leia valitud katselõigus esimene rida, kus `power_kw ≥ 2970`. See vastab 99% piirile. Veerg `power_kw` näitab generaatori elektrivõimsust, `shaft_kw` rootori aerodünaamilist võimsust ja `rpm` rootori pöörlemissagedust.

| Katse | Viimane salvestatud punkt alla piiri | Esimene salvestatud punkt üle piiri |
| --- | --- | --- |
| Käivitumine paigalseisust, 20 m/s (tabel 10) | 97,1 s ja 2967,87 kW | **97,2 s** ja 2982,96 kW |
| Taaskäivitumine pärast seiskamist, 23 m/s (joonis 7) | 27,6 s ja 2958,68 kW | **27,7 s** ja 2980,68 kW |

Esimeses katses vali `test = start` ja `inertia = 28350000` (kg·m²). Teises katses vali `test = restart`. Lõigud `base`, `gust`, `stop`, `hold` ja `restart` moodustavad ühe katse, kus iga lõik jätkub eelmisest olekust. Rootor seiskus tuule kiirusel 25 m/s ja jäi kiirusel 24 m/s kümneks sekundiks seisma. Taaskäivituse aega mõõdeti hetkest, mil tuule kiirus langes 23 m/s-ni ja seiskamislukustus vabanes.

## Uue katseseeria salvestamine

Koosta [katseprogrammid](../README.md#katsed-ja-tulemuste-salvestamine) ja salvesta programmi [experiment](../tools/bem/experiment.cpp) väljund projekti juurkausta faili `runs.csv`. Seejärel käivita samas kaustas järgmine käsk.

```powershell
py -3 katseandmed/kontroll.py runs.csv
```

Linuxis kasuta käsku `python3 katseandmed/kontroll.py runs.csv`. Failinimega käsk kontrollib ainult kolme `start`-katse käivitusaegu. Joonise 7 taaskäivitust saab kontrollida ülaltoodud filtri abil. Hoidla võrdlusfail jääb asukohta `katseandmed/tulemused/runs.csv`.

## Laba ristlõiked ja XFOIL

Käivita projekti juurkaustas `py -3 tools/bem/mesh_sections.py` või Linuxis `python3 tools/bem/mesh_sections.py`. [Skript](../tools/bem/mesh_sections.py) loeb glTF-mudelist laba `Blade_2` tipud ja kirjutab kausta `sections` faili `mesh.csv` ning profiilid `ring02.dat` kuni `ring10.dat`.

Failis [ring05.dat](profiilid/ring05.dat) on lõike 5 koordinaadid juba normeeritud kõõlu pikkuse (2,700 m) suhtes valemi (1.2) järgi. Kõik tabeli 2 väärtused on mõõtmeteta. Näiteks kui `x = 0,5`, on profiili suhteline paksus `0,226305409 − (−0,093596025) ≈ 0,3199`. Tabeli koostamisel ümardati alles lõpptulemused. Faili viimane koordinaadirida kordab esimest, nii et 16 erinevat tippu moodustavad suletud kontuuri.

Kopeeri [ring05.dat](xfoil/ring05.dat) ja [pan160.in](xfoil/pan160.in) tühja kausta. Käivita seal XFOIL 6.99 Windowsi käsurealt (`cmd.exe`) või Linuxi terminalist. Käsk eeldab, et `xfoil` on otsinguteel.

```sh
xfoil < pan160.in > pan160.log 2>&1
```

Parameeter `N` määrab paneelijaotuse sõlmede arvu. Kui `N = 160`, annab [pan160.pol](xfoil/pan160.pol) kohtumisnurgal 6° tõstejõuteguriks 0,7039 ja takistusteguriks 0,02601. Kui `N = 120`, ei koondunud arvutus 5° juures. Seetõttu on vastavad lahtrid koondtabelis tühjad. Algse punktijaotuse hoiatus ja lõpetamisel ilmunud ujukomaaritmeetika teade on säilinud [logis](xfoil/pan160.log).

## CCBlade

Tabeli 9 võrdluskatses kasutavad mõlemad lahendajad [sama geomeetriat ja profiilipolaare](../tools/bem/data/ALLIKAD.txt). Rootori raadius on 63 m ja tuule kiirus 8 m/s. Simulaatoris on arvutuslaba skaleeritud vaikeraadiusele 45 m. XFOIL-i katse kirjeldab eraldi Blenderi laba viiendat ristlõiget.

Võrdluse kordamiseks on vaja paketti WISDEM 4.2.9. Pärast katseprogrammide koostamist ava PowerShell projekti juurkaustas ja käivita järgmised käsud.

```powershell
cmd.exe /c ".\build-physics\Release\bem_check.exe > bem_uus.csv"
py -3 tools/bem/compare_ccblade.py bem_uus.csv cc_uus.csv
```

Linuxis kasuta pärast graafikata versiooni koostamist järgmisi käske.

```sh
./build-physics/bem_check > bem_uus.csv
python3 tools/bem/compare_ccblade.py bem_uus.csv cc_uus.csv
```

[Võrdlusskript](../tools/bem/compare_ccblade.py) lisab faili `cc_uus.csv` iga tööpunkti kohta CCBlade’i arvutatud pöördemomendi, telgjõu ja suhtelised erinevused.

## Vestas V90 võimsuskõver

[Võrdlusandmed](tulemused/v90_comparison.csv) pärinevad dokumendist *Vestas General Specification V90 – 3.0 MW VCS 50 Hz* (0000-5450 V02, 01.10.2008, lk 41). Kasutati režiimi 0 ja õhutihedust 1,225 kg/m³. Veerg `difference_kw` on simulatsiooni ja tootja võimsuse vahe (`simulation_kw − v90_mode0_kw`).

Vali failist [runs.csv](tulemused/runs.csv) read, kus `test = steady` ja tuule kiirus on 4–24 m/s. Iga rida näitab tulemust 600. sekundil. Kiirusel 4 m/s jätkus käivitumine ka pärast seda hetke. Kiirusel 25 m/s rakendus seiskamiskaitse, mistõttu see punkt jäi võrdlusest välja. Suurim erinevus oli 12 m/s juures, kui simulatsioon andis 3000 kW ja tootja võimsuskõver 2544 kW.

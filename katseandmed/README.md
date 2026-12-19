# Tuulegeneraatori simulatsiooni katseandmed

Selles kaustas on bakalaureusetöö „Tuulegeneraatori töö simulatsiooni- ja seiresüsteemi arendus“ arvutuskatsete sisendid ja tulemused. Katseid saab korrata [simulaatori versiooniga 0cc33ea](https://github.com/ayykayoff/Tuulegeneraatori-Simulatsioon/tree/0cc33ea2016ed0c3b7d00ba37db5c852fcae2eb7). Tulemused kirjeldavad simulatsiooni. Võrdlusandmed pärinevad CCBlade’i arvutusest ja Vestas V90 avaldatud võimsuskõveralt.

## Kust leida töös esitatud arvud?

| Koht töös | Fail | Mida kontrollida |
| --- | --- | --- |
| Tabelid 1 ja 2 | [mesh.csv](profiilid/mesh.csv), [ring05.dat](profiilid/ring05.dat) | Lõike 5 asukoht 20,371 m, kõõl 2,70 m, 16 tippu ja kontuuri esimese punkti kordus |
| Tabel 3 ja joonis 3 | [xfoil.csv](tulemused/xfoil.csv), [arvutusfailid](xfoil/) | Viis paneelijaotust ja 13 kohtumisnurka iga jaotuse kohta |
| Joonis 6 ja lisa 3 | [element.csv](tulemused/element.csv) | 17 labaelemendi koormused raadiusel 45 m, tuule kiirusel 8 m/s, kiirussuhtel 7,55 ja kaldenurgal 0° |
| Tabel 9 | [bem.csv](tulemused/bem.csv), [cc.csv](tulemused/cc.csv) | Kahe lahendaja võrdlus 21 tööpunktis 63 m raadiusega võrdlusrootoril |
| Tabelid 10 ja 11 ning joonised 7–9 | [runs.csv](tulemused/runs.csv) | Käivitumine, suunaviga, gondli pöördumine, tuuleiil ja pidurdamine |
| Tabel 12 ja joonis 10 | [v90_comparison.csv](tulemused/v90_comparison.csv), [timing.csv](tulemused/timing.csv) | Võimsus 600. sekundil tuule kiirustel 4–24 m/s ning pikendatud katsed kolmel kiirusel |
| Alapeatükk 5.6 | [baseline.csv](tulemused/baseline.csv), [main.csv](tulemused/main.csv) | Varasema ja täiendatud mudeli tulemused samadel tuule kiirustel |

CSV-failides eraldab veerge koma ja kümnendkohti punkt. Faili `runs.csv` 15 930 andmerida hõlmavad mitut katset. Aeg algab igas katselõigus uuesti. Integratsiooni ajasamm on 0,01 s. Andmete salvestamise sagedus sõltub katsest.

## Käivitumise kontroll

Vali [runs.csv](tulemused/runs.csv) read, kus `test` on `start` ja `inertia` on `28350000`. Tuule kiirus on 20 m/s. Selles katses salvestati andmed iga 0,1 s järel. Generaatori elektrivõimsust näitab `power_kw`, rootori aerodünaamilist võimsust `shaft_kw`.

| Aeg (s) | Elektrivõimsus (kW) | Võrdlus piiriga 2970 kW |
| ---: | ---: | --- |
| 97,1 | 2967,87 | Alla piiri |
| 97,2 | 2982,96 | Esimene salvestatud väärtus üle piiri |

Nimivõimsus on selles katses 3000 kW. 99% piir on 2970 kW. Topeltinertsi korral jõudis elektrivõimsus piirini 196,5 s ja poole väiksema inertsi korral 48,7 s järel.

Käivita järgmine käsk selles kaustas. Skript kasutab ainult Python 3 standardteeki ja jätab andmefailid muutmata.

```powershell
py -3 kontroll.py
```

Skript kontrollib salvestatud polaare, arvutab BEM-i ja CCBlade’i tulemuste suhtelised erinevused ning leiab käivitusajad ja erinevused tootja võimsuskõverast. Linuxis kasuta käsu `py -3` asemel `python3`.

Uue katse jaoks järgi [projekti koostamisjuhendit](https://github.com/ayykayoff/Tuulegeneraatori-Simulatsioon/blob/0cc33ea2016ed0c3b7d00ba37db5c852fcae2eb7/README.md) jaotises „Katsed ja tulemuste salvestamine“. Salvesta programmi `experiment` väljund projekti juurkausta faili `runs.csv`. Uue faili kolme käivitusaja kontrollimiseks käivita projekti juurkaustas järgmine käsk.

```powershell
py -3 katseandmed/kontroll.py runs.csv
```

## Andmeseeriad

- `steady` annab iga tuulekiiruse kohta ühe rea 600. sekundil. Kiirusel 4 m/s jätkus käivitumine veel pärast seda hetke. Kiirus 25 m/s on seiskamiskatse ja jääb tootja võrdlusest välja.
- `start` sisaldab kolme käivitust, mida eristab inertsimoment `inertia` ühikutes kg·m².
- `base`, `gust`, `stop`, `hold` ja `restart` moodustavad ühe katse. Iga järgmine lõik jätkub eelmisest olekust. `brake_knm` on kiiruse piiramiseks rakendatud pidurdusmoment, `shutdown` näitab seiskamiskäsku.
- `projection` sisaldab eri suunavigadega katseid. Tabelis 11 kasutati iga katse esimest rida, kus `time_s` on 0,01 s.
- `aligned` ja `turn` kirjeldavad gondli joondumist pärast tuule suuna muutust. `load` sisaldab võimsuspiire 100%, 80% ja 50% selles järjekorras.

## Profiili arvutus XFOIL-iga

Failid [ring02.dat](profiilid/ring02.dat) kuni [ring10.dat](profiilid/ring10.dat) on saadud 3D-mudeli üheksast mitteümarast ristlõikest. Projekti juurkaustas taastab need käsk `py -3 tools/bem/mesh_sections.py`. Väljundkaust on `sections`. Lõike 5 polaar kirjeldab üht profiili. Kogu rootor kasutab eraldi arvutuslaba ja profiiliandmeid, mille päritolu on kirjeldatud [andmeallikate failis](https://github.com/ayykayoff/Tuulegeneraatori-Simulatsioon/blob/0cc33ea2016ed0c3b7d00ba37db5c852fcae2eb7/tools/bem/data/ALLIKAD.txt).

Kopeeri [ring05.dat](xfoil/ring05.dat) ja näiteks [pan160.in](xfoil/pan160.in) tühja kausta. Käivita seal XFOIL 6.99 Windowsi käsurealt (cmd.exe) või Linuxi terminalist. Käsk eeldab, et programm on otsinguteel.

```sh
xfoil < pan160.in > pan160.log 2>&1
```

Parameeter `N` määrab paneelijaotuse sõlmede arvu. Kui `N = 160`, annab [pan160.pol](xfoil/pan160.pol) kohtumisnurgal 6° tõstejõuteguriks 0,7039 ja takistusteguriks 0,02601. Kui `N = 120`, ei koondunud arvutus 5° juures. Seetõttu on vastavad lahtrid koondtabelis tühjad. Algse punktijaotuse hoiatus ja lõpetamisel ilmunud ujukomaaritmeetika teade on säilinud [logis](xfoil/pan160.log). Võrdluses kasutati polaarifaili salvestatud väärtusi.

## Võrdlusandmed

CCBlade’i võrdluse kordamiseks on vaja paketti WISDEM 4.2.9. Salvesta programmi `bem_check` väljund faili `bem_uus.csv` ja käivita projekti juurkaustas `py -3 tools/bem/compare_ccblade.py bem_uus.csv cc_uus.csv`. Arvutus eeldab samu geomeetria- ja profiiliandmeid mõlemas lahendajas.

V90 võrdlusandmed pärinevad dokumendist *Vestas General Specification V90 – 3.0 MW VCS 50 Hz* (0000-5450 V02, 01.10.2008, lk 41, režiim 0, õhutihedus 1,225 kg/m³). Veerg `difference_kw` on simulatsiooni ja tootja võimsuse vahe.

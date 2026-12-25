# Jousi – moottorin mittaukset (0.13.0)

Moottori mitataan samalla työkalulla ja samoilla tunnusluvuilla kuin vertailuäänitteet
([reference-analysis.md](reference-analysis.md)). Versioiden 0.2.0 ja 0.3.0 vertailuluvut ovat ajosta 25.12.2026 (Linux, GCC 13,
Release). Nuottikohtaiset rivit: [engine_metrics.csv](engine_metrics.csv).

## Versio 0.13

26.12.2026, Linux x64, GCC 14 Release. Painovoiman viisi nopeutta
lasketaan yhteisesti ja pieni askelkulma approksimoidaan.
Ennen ja jälkeen optimoinnin, 48 kHz, 512 näytettä, 375 puskuria,
`jousi_bench --orchestra` täysillä asetuksilla ennen uusien efektien lisäystä.

| Soittajia | CPU ennen | CPU jälkeen | Myöhässä ennen → jälkeen |
|---|---:|---:|---:|
| 16 | 34,1 % | 23,2 % | 3 → 0 |
| 32 | 61,8 % | 56,8 % | 3 → 1 |
| 64 | 114,8 % | 93,1 % | 346 → 63 |

Yksittäisajot vaihtelevat kuormituksen mukaan. Linuxin JUCE-prosessori
vastasi MIDI-nuottiin (huippu 0,184), palautti arvon 0,35 ja piirsi editorin
muistiin. CTest 210/210. Äänilaitetta tai fyysistä koskettimistoa ei testattu.

## Orkesteri

25.12.2026, AMD EPYC 9V74, Linux, GCC 14 Release. Aja
`build/jousi_bench --orchestra`. Neljä säveltä, Patina 52 %, Revontulet,
48 kHz, 512 näytettä, 375 puskuria per tapaus. CPU on yhden ytimen osuus.

| Soittajia | Vertailu | Kaikki päällä | p99 ms kaikilla | Myöhässä kaikilla |
|---|---:|---:|---:|---:|
| 16 | 24,6 % | 28,6 % | 5,99 | 0 |
| 32 | 36,0 % | 61,2 % | 15,52 | 17 |
| 64 | 77,7 % | 123,4 % | 28,29 | 347 |

Erillisessä ajossa gravity=0 muiden uusien säätöjen ollessa päällä
kulutus oli 23,6 / 44,4 / 98,3 %. Mittausympäristön vaihtelu näkyy
myös vertailuissa. 64 soittajan kokoonpano ylittää usein aikarajan.
Kuunteluotteissa Muisti erottui erityisesti vaihdossa kahdeksan sekunnin
kohdalla. Sympatia jäi siinä hienovaraiseksi. Kaikki 19 näytettä tasattiin
noin −23 LUFS:iin.

## Modulaatiot

25.12.2026, 48 kHz, neljä säveltä ja 16 soittajaa. Kiinteä, paine,
vire, molemmat ja molemmat käännettynä. Kaksoiskurkun raakahuiput
olivat 0,852 / 0,783 / 0,973 / 0,759 / 0,755 ja Revontulien
0,733 / 0,708 / 0,737 / 0,711 / 0,763. Kuuntelutaso noin −23 LUFS.
Kiinteä X 0,5 ja kiinteä Y 0,5 tai Revontulissa 0,15.
Perusmittauksen engine_metrics.csv säilyi samana.

## Z-plane

25.12.2026, Linux AMD EPYC 9V74, Release. `build/jousi_bench --filters`,
48 kHz, yksi säie, 512 näytettä (10,67 ms), neljä säveltä, preset 1, lava.
Sekunti lämmitystä ja neljä mittausta varten. Uusinta-ajo renderöintien
päätyttyä. −1 ohittaa suotimen, 23 on Magneettinauha ja 29 Revontulet.

| Soittajia | Malli | Patina | CPU % | p99 ms | Myöhässä |
|---:|---:|---:|---:|---:|---:|
| 16 | -1 | 0.00 | 23.8 | 12.089 | 5/375 |
| 16 | -1 | 0.52 | 20.4 | 4.486 | 0/375 |
| 16 | 23 | 0.52 | 25.3 | 13.385 | 5/375 |
| 16 | 29 | 0.52 | 20.7 | 3.413 | 0/375 |
| 32 | -1 | 0.00 | 41.0 | 7.923 | 3/375 |
| 32 | -1 | 0.52 | 40.3 | 11.841 | 4/375 |
| 32 | 23 | 0.52 | 41.8 | 17.732 | 5/375 |
| 32 | 29 | 0.52 | 43.6 | 9.361 | 2/375 |
| 64 | -1 | 0.00 | 79.7 | 14.787 | 28/375 |
| 64 | -1 | 0.52 | 80.8 | 18.083 | 26/375 |
| 64 | 23 | 0.52 | 77.7 | 15.339 | 20/375 |
| 64 | 29 | 0.52 | 77.3 | 13.032 | 14/375 |

Ajojen vaihtelu ylittää osan suotimien välisistä eroista. Ensimmäisellä
ajolla muiden töiden rinnalla 64 soittajaa ja Magneettinauha ylittivät
aikarajan 145 kertaa. Reaaliaikaan kannattaa kokeilla ensin 16 soittajaa.
Revontulet samalla 27 s fraasilla kuin J09-09 poikkesi erilliskäsittelystä
enimmillään 1,50 × 10⁻⁸ ennen MP3-pakkausta.

## Patina

25.12.2026, 48 kHz, preset 4, lava käytössä. FFmpeg ebur128 ennen tasausta.

| Koe | Puhdas | 52 % | 100 % |
|---|---:|---:|---:|
| tools/fraasi.txt, soittaja | −24,3 LUFS | −26,0 LUFS | −27,3 LUFS |
| Neljä sointua | −16,2 LUFS | −18,0 LUFS | −19,3 LUFS |

Sointukoe käytti asetuksia `--chords --stage --tail 6 --set attack=.58 --set release=.9 --set ensemble=1`.
Nolla-asennon WAV oli tavulleen sama kuin 0.8:n vertailuraita J08-12.
Kuunteluversiot tasattiin raitakohtaisesti noin −23 LUFS:iin. Lyhyissä
melodiaotteissa täyden Patinan huojunta erottui selvästi. Puoliväli ja
Kirjaston Magneettinauha yhdessä kuulostivat pehmeämmiltä.
Tämän version erillistä Patinan CPU-kustannusta ei mitattu.

## Sointivärit ja takarivit

Linux, AMD EPYC 9V74, GCC 14.2 Release, 48 kHz, yksi säie.
`build/jousi_bench --rows` lämmittää moottoria sekunnin ja mittaa neljä sekuntia
pitkää sointua 48, 55, 60, 64. Kaksi ajoa, CPU-aika prosentteina yhden ytimen
reaaliaikabudjetista ja seinäkellolla mitatut puskurin aikarajan ylitykset.
Pilviympäristön muu kuorma voi vaikuttaa. Katedraali käyttää omaa rear-arvoaan 0,75.

| Kokoonpano | 128 CPU % | Ylitykset / 1500 | 512 CPU % | Ylitykset / 375 |
|---|---:|---:|---:|---:|
| 16 | 16,6 / 18,1 | 4 / 5 | 17,6 / 18,2 | 0 / 0 |
| 16 ja takarivit | 18,0 / 18,3 | 11 / 11 | 17,6 / 16,9 | 0 / 0 |
| 32 | 36,1 / 37,3 | 28 / 28 | 37,1 / 36,3 | 4 / 2 |
| 64 | 73,8 / 74,4 | 105 / 121 | 72,9 / 73,1 | 26 / 18 |
| Katedraali | 19,8 / 17,5 | 15 / 2 | 17,2 / 16,8 | 1 / 0 |

Kuuntelun 19 sekunnin Silk Tasto -kokeessa kanavakorrelaatio oli 16 soittajalla
0,756 ja takariveillä 0,586. Monosumman (L+R)/2 teho suhteessa kanavien
keskitehoon oli −0,57 ja −1,01 dB. Tämä mittaa koko tiedostoa.

Presetit 13–18 samalla melodia- ja sointusyötteellä. Lisää 14:lle, 17:lle ja
18:lle kumpaankin komentoon `--surge .78`. Säätimien erilliskokeissa
käytä sointukomentoa presetillä 4 ja yhtä kenttää kerrallaan
(esimerkiksi `--set shimmer=1`). Rivitestissä vaihda desks arvoksi 1, 2 ja 4.
Lisää yhden ryhmän takarivikokeeseen `--set rear=1`.

```sh
build/jousi_render soinnut.wav --preset 13 --chords --stage --tail 6 --set attack=.58 --set release=.9 --set ensemble=1
build/jousi_render melodia.wav --preset 13 --score tools/fraasi.txt --performer --tail 6 --stage --set attack=.105 --set release=.39
build/jousi_render rivit.wav --preset 1 --stage --set ensemble=1 --notes 48,55,60,64 --hold 13 --tail 6 --set attack=2.6 --set release=4 --desks 1
```

Äänet tasattiin FFmpeg ebur128 -mittauksen mukaan vakiovahvistuksella
noin −23 LUFS:iin. Viimeiset 150 ms häivytettiin ennen 320 kbit/s MP3-pakkausta.

## Lava ja vyöry

Viisi 27 sekunnin koetta. Pito 21 s ja häntä 6 s. Neljä ensimmäistä
käyttävät samaa sointua ja siementä. Sellot soittavat alempaa mollisointua.
Koko tiedoston kanavakorrelaatio sekä vasemman ja oikean kanavan
tehosuhde puolen sekunnin ikkunoissa välillä 4–21 s. Positiivinen
arvo tarkoittaa vasenta painotusta. Tasot ennen MP3-kuuntelun tasausta
(−22 LUFS, FFmpeg ebur128, kiinteä vahvistus).

| Koe | LUFS | L/R-korrelaatio | L/R-tasoero dB |
|---|---:|---:|---:|
| Alkuperäinen 64 | −20,9 | 0,691 | −1,44 … 1,34 |
| Lava 64 | −21,0 | 0,752 | −2,06 … 1,00 |
| Vyöry 64 | −20,3 | 0,763 | −6,07 … 5,03 |
| Vyöry 32 | −16,5 | 0,760 | −5,23 … 5,43 |
| Sellovyöry 64 | −21,2 | 0,619 | −7,49 … 6,25 |

```sh
build/jousi_render J07-0.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 21 --tail 6 --desks 4
build/jousi_render J07-1.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 21 --tail 6 --desks 4 --stage
build/jousi_render J07-2.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 21 --tail 6 --desks 4 --stage --surge 1
build/jousi_render J07-3.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 21 --tail 6 --desks 2 --stage --surge 1
build/jousi_render J07-4.wav --preset "Cello Section" --notes 36,43,48,51 --desks 4 --hold 21 --tail 6 --set attack=3.1 --set release=4 --stage --surge 1
```

### Prosessoriaika

Aja Release-koonnin jälkeen `build/jousi_bench`. Tässä kaksi ajoa
Linux-pilviympäristössä (AMD EPYC 9V74, GCC 14.2, -O3, 48 kHz).
Kukin koe lämmittää moottoria sekunnin ajan ja käsittelee neljä sekuntia
ääntä yhdellä säikeellä. Soolossa yksi nuotti, muissa neljä (48, 55, 60, 64).
Myös sellokuorman testi käyttää tätä samaa sointua. CPU on prosessin
käyttämä aika suhteessa tuotetun äänen kestoon. 100 % vastaa yhtä ydintä.
Myöhästymiset lasketaan seinäkellosta. Rajat ovat 2,67 ja 10,67 ms.
Ajastus ja ympäristön muu kuorma vaikuttavat tuloksiin. Tämä on synteesin
erillistesti ilman ääniajuria tai isäntäohjelmaa.

| Kokoonpano | Puskuri | CPU % 1 / 2 | p99 ms 1 / 2 | Ylitykset 1 / 2 | Puskureita per ajo |
|---|---:|---:|---:|---:|---:|
| Soolosello | 128 | 3.0 / 3.9 | 0.842 / 1.147 | 1 / 3 | 1500 |
| Lava 16 | 128 | 19.7 / 19.1 | 2.093 / 2.187 | 9 / 8 | 1500 |
| Vyöry 32 | 128 | 41.6 / 54.7 | 5.386 / 8.219 | 65 / 133 | 1500 |
| Alkuperäinen 64 | 128 | 72.2 / 73.8 | 5.256 / 5.313 | 122 / 126 | 1500 |
| Lava 64 | 128 | 68.5 / 68.9 | 4.144 / 4.642 | 70 / 115 | 1500 |
| Vyöry 64 | 128 | 64.8 / 74.2 | 3.750 / 5.751 | 46 / 148 | 1500 |
| Sellovyöry 64 | 128 | 95.3 / 93.5 | 5.755 / 6.258 | 342 / 278 | 1500 |
| Soolosello | 512 | 2.2 / 2.6 | 0.575 / 1.487 | 0 / 0 | 375 |
| Lava 16 | 512 | 15.5 / 16.7 | 3.545 / 5.253 | 0 / 1 | 375 |
| Vyöry 32 | 512 | 37.0 / 34.8 | 8.964 / 8.046 | 1 / 1 | 375 |
| Alkuperäinen 64 | 512 | 75.7 / 73.3 | 15.172 / 19.052 | 32 / 34 | 375 |
| Lava 64 | 512 | 75.9 / 66.7 | 15.445 / 13.046 | 33 / 14 | 375 |
| Vyöry 64 | 512 | 110.5 / 66.1 | 28.865 / 11.429 | 191 / 7 | 375 |
| Sellovyöry 64 | 512 | 115.8 / 90.8 | 29.386 / 16.130 | 200 / 76 | 375 |

## Jousisto ja soittaja

0.6.0, Linux, GCC 14.2, 48 kHz. Koko stereotiedoston FFmpeg ebur128
ja NumPyn kanavakorrelaatio ennen kuuntelutason tasausta.

| Koe | LUFS | Huippu | L/R |
|---|---:|---:|---:|
| Silkkipadi 16 | −15,1 | 0,613 | 0,754 |
| Silkkipadi 64 | −21,1 | 0,304 | 0,690 |
| Sellot 64 | −21,2 | 0,324 | 0,619 |
| Suora | −24,4 | 0,211 | 0,947 |
| Soittaja | −24,4 | 0,228 | 0,948 |

Koekuuntelussa jokaisen raidan tavoite oli −22 LUFS vakiovahvistuksella.
Perusmoottorin mittaus ajettiin myös komennolla
`python tools/measure_engine.py build/jousi_render`. Sellon mf-painopiste
oli 618 Hz ja viulun 801 Hz.

```sh
build/jousi_render J06-0.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 13 --tail 6
build/jousi_render J06-1.wav --preset "Silk Tasto" --set ensemble=1 --set attack=2.6 --set release=4 --notes 48,55,60,64 --hold 13 --tail 6 --desks 4
build/jousi_render J06-2.wav --preset "Cello Section" --notes 36,43,48,51 --desks 4 --hold 13 --tail 6 --set attack=3.1 --set release=4
build/jousi_render J06-3.wav --preset "Cello Solo" --score tools/fraasi.txt
build/jousi_render J06-4.wav --preset "Cello Solo" --score tools/fraasi.txt --performer
```

## Mitattu runko (0.5.0)

Linux, GCC 13, 25.12.2026. Perusmittauksen 54 riviä ([engine_metrics.csv](engine_metrics.csv)) eivät
muuttuneet, kaikkien yhdentoista vanhan presetin WAV-tiedostot täsmäsivät tavulleen 0.4.0:aan
(`--notes 36,55,62 --stagger .2 --hold 2 --tail .48`, Release) ja viisi vanhaa MP3-näytettä syntyivät samoina.

**Pörinän mittari.** Signaali rajataan kaistalle, siitä otetaan verhokäyrä ja mitataan, kuinka syvään
verhokäyrä sykkii perustaajuudella (kolme ensimmäistä kerrannaista, suhteessa keskiarvoon). Pulssijono
antaa arvon noin 1 tai yli, vaiheiltaan hajonnut ääni selvästi alle. Mittari on tätä työtä varten tehty,
eikä sillä ole yleistä kuulokynnystä.

Kahdeksan yksittäistä nuottia C2–D4, ff, mediaani. Vertailu: Iowan 2012-sarja (kaiuton huone).

| | 300–800 Hz | 0,8–1,6 kHz | 1,6–3,2 kHz | 3,2–6,4 kHz | Vierekkäisten osasävelten ero | Energia yli 1 kHz |
|---|---:|---:|---:|---:|---:|---:|
| Äänite | 0,74 | 0,71 | 0,65 | 0,62 | 5,1 dB | −16,0 dB |
| 0.4.0 Rosin Close | 0,93 | 1,11 | 1,13 | 1,04 | 2,6 dB | −6,2 dB |
| 0.4.0 Cello Dark | 0,44 | 0,52 | 1,21 | 1,12 | 3,4 dB | −13,1 dB |
| 0.5.0 Cello Dark + `resonance` 1, `depth` 0 | 0,62 | 0,45 | 0,64 | 0,61 | 5,9 dB | −17,6 dB |

Runko on sovitettu samaan sarjaan, josta vertailunuotit ovat, joten taulukko kertoo sovituksen
onnistuneen. Riippumattomampi vertailu on alla.

**Konserttiäänite.** Soolosellokappaleen alku (30 s, 20 yli 0,7 s:n nuottia), jota ei käytetty rungon
sovitukseen. Moottoria ohjattiin äänitteestä mitatulla sävelkorkeudella ja voimakkuudella
(`jousi_render --score`, Cello Solo, `--bend 0.1`). Äänitettä ja ohjaustiedostoa ei ole repossa.

| | 0,8–1,6 kHz | 1,6–3,2 kHz |
|---|---:|---:|
| Äänite (salissa) | 0,34 | 0,26 |
| 0.4.0 (`Walton-B.mp3`) | 0,98 | 1,37 |
| 0.5.0 kuivana | 0,49 | 0,47 |
| 0.5.0 ja jälkikäteen lisätty huonekaiku | 0,37 | 0,32 |

Kolmasosaoktaavien mediaaniero äänitteeseen oli 0.5.0:lla enintään 5 dB välillä 80 Hz – 2,5 kHz (yksi
kaista 1,6 kHz:ssä −7 dB) ja −7…−13 dB yli 3 kHz:n. Huonekaiku tehtiin mittausskriptissä, ei moottorissa.
Jousen asetuksia (`position` 0,48) ja suhinan tasoa säädettiin tämän äänitteen perusteella, joten
sekään ei ole täysin riippumaton.

**Presetit** (sama mittaus kuin kohdassa 2):

| Preset | Kaltevuus dB/okt | H1–3 | H8+ | Painopiste | Jäännös | Soinnun RMS | L/R-korrelaatio |
|---|---:|---:|---:|---:|---:|---:|---:|
| Cello Solo | −10,0 | 84,8 % | 1,29 % | 635 Hz | 0,32 % | −18,4 dBFS | 0,79 |
| Cello Section | −9,9 | 91,2 % | 0,82 % | 572 Hz | 0,43 % | −16,1 dBFS | 0,45 |

Yhden Cello Solo -nuotin L/R-korrelaatio on 0,99. Nuottien tasot (mf, MIDI 36–69) pysyvät rungon kanssa
3 dB:n sisällä vanhasta mallista. **Testit:** 121/121, Release sekä ASan ja UBSan (vuototarkistus pois).

**Kuuntelemalla ei ole tarkistettu mitään.** Kaikki yllä on mittausta.

## Soolosellon vertailu

Versio 0.4.0, Linux, GCC 14.2, Release, 25.12.2026. Ajo `tools/measure_engine.py`
tuotti samat 54 perusmittausriviä kuin 0.3.0. Niissä `depth` on nolla.
Kaikkien yhdeksän vanhan asetuksen WAV-tiedostot täsmäsivät tavulleen saman kääntäjän
0.3.0-ajoon asetuksilla `--notes 36,55,62 --stagger .2 --hold 2 --tail .48`.

| Preset | Kaltevuus dB/okt | H1–3 | H8+ | Painopiste | Soinnun RMS |
|---|---:|---:|---:|---:|---:|
| Cello Dark | −9,5 | 85,6 % | 3,48 % | 577 Hz | −17,4 dBFS |
| Cello Carry | −10,1 | 93,7 % | 1,33 % | 472 Hz | −17,5 dBFS |

Spektriluvut ovat MIDI-sävelten 55 ja 67 mediaaneja ja taso viiden sävelen soinnusta.
Matalan C:n painotusta voi tarkistaa erikseen seuraavilla komennoilla.

```sh
build/jousi_render tumma.wav --preset "Cello Dark" --notes 36 --vel .62 --hold 2 --tail .1
build/jousi_render kantava.wav --preset "Cello Carry" --notes 36 --vel .62 --hold 2 --tail .1
```

Hann-ikkunalla välillä 0,5–1,5 s laskettiin osasävelten teho ±4 %:n kaistalla.
Tummassa H2 ylitti H3:n noin 10,5 dB. Kantavassa H3 ylitti H2:n noin 5,7 dB.
Valintaan vaikutti havainto kahdesta esityksestä. Soolosellossa C2:n kohdalla korostui
noin 131 Hz. Pianon kanssa saman sävelen kohdalla erottui noin 197 Hz. Näistä ei voi
päätellä, miten suuri osa johtui soittimesta, esityksestä, mikrofonista tai tilasta.

Erillisissä Chopin-kokeissa 14,35 ja 14,50 sekunnin ympäriltä mitattu yli 800 Hz:n
energiaosuus muuttui Tummassa 2,0 dB ja Kantavassa 2,4 dB (100 ms:n Hann-ikkuna).
Aiemmassa Laulava-kokeessa vastaava ero oli 13,9 dB. Myös renderöintitapa muuttui.
Vertailu ei eristä yksittäisen säätimen vaikutusta. Suurin vaihtoja ympäröivä
K-painotetun tason ero oli uusissa versioissa 2,3 ja 2,5 dB, kun verrattiin
mediaaneja 40–128 ms ennen ja jälkeen vaihdon. Pelkkä ero ei kerro, oliko muutos
musiikillisesti toivottu. Kuunteluarviota ei ole vielä tehty.

## Toistaminen

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build
python tools/measure_engine.py build/jousi_render docs/engine_metrics.csv
```

Skripti renderöi nuotit `jousi_render`-ohjelmalla väliaikaiskansioon, analysoi ne
`analyze_references.py`:n `measure()`-funktiolla ja tulostaa alla olevat taulukot. Tarvitaan numpy,
scipy ja ffmpeg. Ajo kestää alle minuutin.

## 1. Sointi vertailuäänitteisiin nähden

Vertailu: Iowan vanhempi aineisto, 15 nuottia / soitin / dynamiikka. Moottori: oletusasetukset,
`body` 0 (sello, G2–B3) ja 1 (viulu, G3–B4), samat sävelalueet. Luvut ovat mediaaneja.

**Sopimus:** pp = velocity 0,2, mf = 0,6, ff = 1,0. Tämä vastaavuus on valinta, ei mittaus.

| | | Kaltevuus dB/okt | | | Osasävelet 1–3 % | | | Osasävelet 8+ % | | | Painopiste Hz | | |
|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| | | äänite | 0.2.0 | **0.3.0** | äänite | 0.2.0 | **0.3.0** | äänite | 0.2.0 | **0.3.0** | äänite | 0.2.0 | **0.3.0** |
| Sello | pp | −6,8 | −9,4 | **−6,4** | 70,7 | 93,8 | **75,5** | 8,0 | 1,1 | **6,8** | 499 | 304 | **452** |
| Sello | mf | −5,3 | −9,1 | **−5,2** | 58,6 | 93,2 | **63,3** | 13,8 | 1,5 | **13,6** | 611 | 316 | **618** |
| Sello | ff | −4,2 | −8,7 | **−4,0** | 40,4 | 92,2 | **48,8** | 25,6 | 2,0 | **22,4** | 857 | 340 | **844** |
| Viulu | pp | −10,9 | −12,1 | **−10,0** | 90,3 | 97,5 | **91,3** | 1,5 | 0,3 | **1,8** | 716 | 374 | **598** |
| Viulu | mf | −7,4 | −11,5 | **−8,1** | 74,7 | 96,8 | **82,0** | 5,0 | 0,5 | **5,4** | 951 | 389 | **801** |
| Viulu | ff | −5,7 | −10,9 | **−6,0** | 58,5 | 96,1 | **66,2** | 11,9 | 0,7 | **13,6** | 1338 | 410 | **1174** |

Mitä tästä voi päätellä ja mitä ei:

- 0.2.0 oli selvästi äänitteitä tummempi, eikä velocity juuri muuttanut sointia (sellon kaltevuus
  0,7 dB/okt pp–ff, äänitteissä 2,6). 0.3.0 seuraa äänitteitä kaikissa neljässä tunnusluvussa.
- Moottorin kertoimet on **sovitettu tähän samaan aineistoon**. Taulukko näyttää, että sovitus
  onnistui. Se ei ole riippumaton todiste siitä, että moottori kuulostaa jouselta.
- Aineisto on yksi soitin ja yksi mikrofonin paikka (noin 1,5 m) per soitin. Vuoden 2012 sessiossa
  ff-kaltevuus on −9 dB/okt, eli eri äänitys antaisi tummemman tavoitteen. Vanhempi aineisto valittiin,
  koska siinä on kolme dynamiikkaa ja projektin tavoite on läheltä kuultu jousi.
- Viulun painopiste jää äänitteitä matalammalle (801 / 951 Hz). Neljän resonanssin runko ei tavoita
  kaikkea, mitä viulun tallan seudulla tapahtuu.
- Kaksi tunnuslukua neljästä mittaa lähes samaa asiaa (kaltevuus ja 8+ -osuus). Yksittäisten
  osasävelten tasoja ei ole sovitettu.

**Harmonisten ulkopuolinen energia** (jäännös) on moottorissa oletuksilla 0,2–1,4 % ja äänitteissä
0,07–0,3 %. Ero tulee `life`- ja `wildness`-säätimien luiston heilunnasta, ei kohinakerroksesta.
Äänitteet on tehty kaukaa, ja tavoite on lähiääni, joten tätä ei ole viritetty äänitteiden tasolle.

## 2. Presetit

MIDI 55 ja 67, velocity 0,8 (mediaani kahdesta). Taso, huippu ja L/R-korrelaatio viiden nuotin
soinnusta 48-55-60-64-67.

| Preset | Kaltevuus | | 8+ % | | Jäännös % | | RMS dBFS | | L/R-korrelaatio | |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** |
| Rosin Close | −10,0 | **−6,7** | 0,8 | **8,8** | 0,6 | **1,9** | −23,4 | **−16,6** | 1,00 | **1,00** |
| Silk Tasto | −13,1 | **−8,8** | 0,1 | **2,1** | 0,2 | **0,2** | −21,9 | **−16,0** | 0,91 | **0,66** |
| Cello Choir | −10,3 | **−7,0** | 0,7 | **6,7** | 0,5 | **0,8** | −21,9 | **−16,0** | 0,89 | **0,67** |
| Glass Bridge | −7,5 | **−3,4** | 6,0 | **28,1** | 4,0 | **4,5** | −23,5 | **−17,8** | 0,93 | **0,74** |
| Warm Quartet | −10,4 | **−6,4** | 0,5 | **8,2** | 0,4 | **0,8** | −22,9 | **−17,1** | 0,90 | **0,75** |
| Fraying Hair | −8,0 | **−4,0** | 2,7 | **22,9** | 9,9 | **11,1** | −24,6 | **−18,0** | 0,97 | **0,85** |
| Frozen Lake | −12,0 | **−7,8** | 0,2 | **4,1** | 1,0 | **1,5** | −23,1 | **−17,4** | 0,87 | **0,62** |
| Rosin Contact | −9,9 | **−6,4** | 1,0 | **9,6** | 0,7 | **3,5** | −23,4 | **−16,6** | 1,00 | **1,00** |
| Fraying Contact | −7,7 | **−3,4** | 4,0 | **23,4** | 9,7 | **20,5** | −25,3 | **−17,4** | 0,97 | **0,85** |

- Presetien arvoihin ei ole koskettu. Sama asetus soi nyt kirkkaammin, kovempaa ja leveämpänä.
- `bite` kuuluu nyt: Rosin Close → Rosin Contact nostaa jäännöksen 1,9 → 3,5 %. Versiossa 0.2.0
  ero oli 0,6 → 0,7 %.
- Rosin-presetit ovat lähes monoja, koska niiden `width` on 0,27 ja `ensemble` 0,15.
- 0.2.0:n tasoluvut on mitattu kyllästyksen jälkeen.

## 3. Lähtöaste

Sama sointu `gain`-arvoilla 0,1 ja 0,65 (`life` = `vibrato` = `wildness` = `grain` = 0, velocity 0,8).
Pienen gainin ajo on lineaarinen vertailu. Jokaiseen 10 ms:n ikkunaan sovitetaan oma kerroin, jolloin
hidas tason muutos ei näy särönä. Jäljelle jäävä ero on aaltomuodon säröä.

| | Huippu | | Tasonpudotus dB | | Särö % | |
|---|---:|---:|---:|---:|---:|---:|
| | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** | 0.2.0 | **0.3.0** |
| 1 nuotti | 0,077 | **0,205** | −0,36 | **0,00** | 1,26 | **0,000** |
| 3 nuottia | 0,183 | **0,568** | −0,75 | **0,00** | 2,98 | **0,000** |
| 6 nuottia | 0,246 | **0,634** | −0,93 | **0,00** | 3,84 | **0,017** |
| 12 nuottia | 0,353 | **0,900** | −1,44 | **−0,06** | 5,72 | **0,462** |

0.2.0 ajoi koko miksauksen käyrän `x / (1 + |x|)` läpi, joka säröytti jo yhtä nuottia. 0.3.0 on
lineaarinen kynnykseen 0,70 asti. Kahdentoista nuotin soinnussa rajoitin liikuttaa tasoa 1,4 dB:n
alueella, mikä kuuluu kompressiona eikä särönä.

## 4. Kohinakerros

`life` = `wildness` = 0, mf, mediaani kolmesta nuotista. Jäännös = harmonisten ulkopuolinen energia.

| `grain` | Sello | Puoliväli | Viulu | 0.2.0 (sello) |
|---:|---:|---:|---:|---:|
| 0 | 0,05 % | 0,05 % | 0,05 % | 0,05 % |
| 0,3 | 0,09 % | 0,10 % | 0,10 % | 0,05 % |
| 0,65 | 0,63 % | 0,73 % | 0,67 % | 0,05 % |
| 1,0 | 2,72 % | 3,11 % | 2,87 % | 0,06 % |
| 1,0 ja `bite` 0,85 | 3,98 % | 4,99 % | 5,01 % | 0,08 % |

Versiossa 0.2.0 `grain` ei käytännössä lisännyt kohinaa. Kuultu rouheus tuli `wildness`-säätimestä.

## 5. Aaltoputken kontakti

Pelkkä aaltoputken aalto, `grain` 0,95, MIDI 28–96. Vire suhteessa nuottiin ja se, soiko kerros.

| Asetus | 0.2.0 | 0.3.0 |
|---|---|---|
| Oletus (paine 0,46, nopeus 0,48) | soi, −4 … +3 senttiä | soi, −4 … +3 senttiä |
| Paine 0,84, nopeus 0,22, paikka 0,77 (Fraying) | vaikenee MIDI 84:stä ylöspäin | soi, −1 … +7 senttiä |
| Paine 1,0, nopeus 0,10, paikka 0,77 | vaikenee kaikkialla | soi, −1 … +9 senttiä |
| Paine 0,20, nopeus 0,80, paikka 0,77 | vaikenee MIDI 96:ssa | soi, −1 … +7 senttiä |
| Paine 0 | ei pitoa | ei pitoa (tarkoituksella) |

## 6. Suorituskyky

Ks. [moottori.md](moottori.md#suorituskyky). 12 ääntä vie 14–28 % yhdestä ytimestä soittajien määrän
mukaan (0.2.0: 30 %). Mittaus on tehty jaetulla palvelimella, ja luvut heiluvat ajosta toiseen
pari prosenttiyksikköä.

## 7. Testit

`ctest` ajaa 112 tarkistusta. Uudet testit kattavat sidonnan, pedaalin, resonanssien nollauksen ja painotuksen. 0.3.0:n uudet tarkistukset mittaavat
spektrin suoraan (osasävelten tehot staattisella asetuksella) ja sitovat sen vertailuäänitteiden
lukuihin: 8+ -osuus mf-voimakkuudella sellolla 9–20 % ja viululla 3–8 %, velocityn vaikutus, rungon
vaikutus, kohinan kuuluvuus, lähdön lineaarisuus, rajoittimen katto, stereokuva, kontaktin luistot
raskaalla jousella, pitch bend ja pedaali. Testit ajetaan GitHub Actionsissa Linuxilla ja Windowsilla.

## Kuuntelunäytteet

### 0.5.0 · Mitattu runko

| Tiedosto | Kesto | Sisältö |
|---|---|---|
| [jousi-soolo.mp3](../samples/jousi-soolo.mp3) | 46 s | Oma fraasi [`tools/fraasi.txt`](../tools/fraasi.txt) kahdesti: Cello Dark (0.4.0), sitten Cello Solo |

### 0.4.0 · Soolosellon vertailuparit

Kaikki kolme tiedostoa ovat stereo-MP3-tiedostoja (48 kHz, 320 kbit/s). Kuuntele Chopin-parin samaa kohtaa äänenvoimakkuutta muuttamatta.

| Tiedosto | Kesto | Sisältö |
|---|---|---|
| [Jousi-Chopin-Tumma.mp3](../samples/Jousi-Chopin-Tumma.mp3) | 1 min 52 s | Cello Dark, `focus = 0.04` |
| [Jousi-Chopin-Kantava.mp3](../samples/Jousi-Chopin-Kantava.mp3) | 1 min 52 s | Cello Carry, `focus = 0.96` |
| [Walton-B.mp3](../samples/Walton-B.mp3) | 30 s | Jousen soittama ote alkuperäisesityksestä mitatun ohjauksen mukaan |

**Chopin.** Frédéric Chopinin h-mollipreludin op. 28 nro 6 vasemman käden osuus, tahdit 1–26
(Catelin, Pariisi, n. 1839, I vihko, s. 8). Ajoitus on sama molemmissa versioissa.
Kuuntele erityisesti pitkän äänen jatkuvuutta kohdassa 14–15 s ja matalan rekisterin sointia noin 49 s kohdalla.

**Walton.** William Waltonin *Passacaglia* soolosellolle (1982). B vastaa vertailuäänitteen
sekunteja 3,25–33,25: äänitteen sävelkorkeuden, voimakkuuden ja sointivärin muutokset ohjaavat
Jousen synteesiä. Alkuperäistä ääntä ei ole miksattu B:hen, ja soolosello on kuivana keskellä.
Vertailuäänite itse (aiemmin `Walton-A.mp3`) poistettiin reposta 25.12.2026, koska
vertailuäänitteitä ei commitoida. Vertailua varten se pitää hankkia itse. Kuuntele matalaa C:tä
noin 8,5 s kohdalla ja voimakkuuden kasvua noin 13 s kohdalla.

### 0.3.0 · Viisi sointinäytettä

[`samples/`](../samples) – tehty komennolla `python tools/make_samples.py build/jousi_render samples`.
Jokainen näyte on tasattu −21 dBFS RMS -tasoon.

| Tiedosto | Sisältö |
|---|---|
| `jousi-sointu.mp3` | Warm Quartet, C3-G3-C4-E4-G4 porrastettuna, velocity 0,7 |
| `jousi-sello.mp3` | Cello Choir, C2-G2-E3-G3, velocity 0,75 |
| `jousi-dynamiikka.mp3` | Rosin Close, G3 voimakkuuksilla 0,2 / 0,6 / 1,0 |
| `jousi-hartsi.mp3` | Rosin Contact D3, sitten Fraying Contact D4 |
| `jousi-lasi.mp3` | Glass Bridge, G4-D5 |

### Kakofonia 0.12.0

Neljä stemmaa, leader 0,7 ja ensemble 1. Viisi ottoa 25 prosenttiyksikön
välein. Huiput ennen tasausta 0,633 / 0,643 / 0,593 / 0,619 / 0,671.
Yllä oleva kuormituskoe tehtiin ennen Kakofonian lisäystä.

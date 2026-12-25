# Jousi

Kokeellinen, kokonaan synteettinen jousisoitinpadien moottori. Moottori ei käytä PCM-näytteitä eikä sisällä
kappalegeneraattoria. Tavoitteena on läheltä kuullun jousen rouheus, orgaaninen elävyys sekä viulu- ja
sellomaisten sointien jatkuva välimuoto.

**Versio 0.13.0** (26.12.2026). Itsenäisen C++17-moottorin lisäksi mukana ovat JUCE 8 -erillissovellus ja VST3.

## Windows x64

GitHub Actionsin Build-työn Jousi-Windows-x64-paketti sisältää erillissovelluksen
ja koko Jousi.vst3-kansion. Paikallinen käännös Visual Studio 2022:n C++-työkaluilla ja CMake 3.22+:lla

```powershell
cmake -S . -B instrument -A x64 -DJOUSI_INSTRUMENT=ON
cmake --build instrument --config Release --parallel 3
```

Tuotteet löytyvät kansiosta `instrument/JousiInstrument_artefacts/Release`.
CMake käyttää asennettua JUCEa tai hakee version 8.0.6.
Erillissovelluksessa valitse ääni- ja MIDI-laitteet asetuksista.
MIDI-painike oppii seuraavan CC-viestin, uusi painallus poistaa sidoksen.
Lukko suojaa sivun arvonnalta. Vedä lavan pisteitä vaakasuunnassa.
XY-kenttä ohjaa valittua suodinta. Tarkkuus pienentää osasävelmäärää.
[Uudet sointisäädöt](docs/moottori.md#soittotavat) · [Mittaukset](docs/mittaukset.md#versio-013)

## Orkesteri ja matriisi

Kokeile Kakofoniaa lisäämällä komentoon `--set cacophony=.75`. Nolla pitää stemmat koossa ja yksi vie hajonnan äärimmilleen.

```sh
build/jousi_render sali.wav --preset 1 --chords --stage --set ensemble=1 --set orchestra=1 --set leader=.7 --set intonation=.8 --set memory=.5 --set sympathy=.9 --filter 29 --set zX=.48 --route chaos x .32 --route synchrony y .7
build/jousi_bench --orchestra
```

[Stemmat, sointisäädöt ja reititys](docs/moottori.md#orkesteri)

## Soittajien ohjaama suodatus

`build/jousi_render liike.wav --preset 1 --notes 48,55,60,64 --stage --hold 20 --tail 6 --surge .86 --set ensemble=1 --filter 24 --set zPressure=1 --set zSpread=1`

Jousikuorma ohjaa X-akselia ja virehajonta Y-akselia. Molempien
syvyys on −1…1. Käännä liike asettamalla perusarvoksi 1 ja syvyydeksi −1.
[Modulaatiot](docs/moottori.md#modulaatiot)

## Z-plane

Kaikki 30 mallia ovat Performance-kerroksessa. Listaa ne ja kokeile pitkää sointua.

```sh
build/jousi_render --filters
build/jousi_render nauha.wav --preset 1 --notes 48,55,60,64 --hold 20 --tail 6 --stage --set ensemble=1 --set patina=.52 --filter Magneettinauha --sweep 20
build/jousi_bench --filters
```

[Ohjaimet ja viive](docs/moottori.md#z-plane) · [Kuormitus](docs/mittaukset.md#z-plane)

## Patina

`build/jousi_render nauha.wav --preset 4 --chords --set patina=.52`

Patina (0–1) vie jouset kohti vanhaa nauhakoskettimistoa. Kokeile ensin
puoliväliä ja kuuntele sitten täyttä huojuntaa pitkällä soinnulla.
[Toiminta](docs/moottori.md#patina) · [Vertailu](docs/mittaukset.md#patina)

## Kuusi sointiväriä ja virtuaaliset takarivit

Presetit 13–18 ovat Jäätynyt katedraali, Hylätty avaruusasema, Kuolleiden kuoro,
Hyönteisparvi, Meri Titanilla ja Epävakaa todellisuus. Kokeile samaa ääntä
soinnuilla ja [omalla sellofraasilla](tools/fraasi.txt).

```sh
build/jousi_render soinnut.wav --preset 13 --chords --stage --tail 6
build/jousi_render melodia.wav --preset 15 --score tools/fraasi.txt --performer --tail 6
build/jousi_render sointi.wav --preset 4 --chords --set shimmer=0.8 --set rear=0.7
build/jousi_bench --rows
```

[Ohjaimet](docs/moottori.md#sointivärit) · [Kuuntelukokeet ja kuormitus](docs/mittaukset.md#sointivärit-ja-takarivit)

## Lava ja vyöry

`--stage` sijoittaa soittajat ryhmittäin stereokuvaan. `--surge 1` lähettää
jousiston läpi hitaasti liikkuvan aallon. Syvyys on säädettävissä välillä 0–1.
[Kuuntelukokeet ja kuormitus](docs/mittaukset.md#lava-ja-vyöry).

## Jousisto ja soittaja

Valitse 2–4 neljän soittajan ryhmää säveltä kohti valitsimella `--desks`.
Yksi ryhmä käyttää presetin alkuperäistä kokoa. Yksiäänisen nuottirivin
`--performer` tulkitsee jousenvaihdot ja fraasien loput. Katso
[kuuntelukokeet ja komennot](docs/mittaukset.md#jousisto-ja-soittaja).

## Kuuntele

### 0.5.0 · Mitattu sellon runko

- [Sama fraasi kahdesti](samples/jousi-soolo.mp3) (46 s): ensin 0.4.0:n Cello Dark, sitten uusi Cello Solo. Kuuntele, pöriseekö ääni vielä sahalaitamaisesti.

### 0.4.0 · Soolosellon vertailuparit

- **Chopin, preludi h-molli op. 28 nro 6** · [Tumma](samples/Jousi-Chopin-Tumma.mp3) ja [Kantava](samples/Jousi-Chopin-Kantava.mp3) (1 min 52 s kumpikin). Sama vasemman käden melodia kahdella rungon painotuksella.
- **Walton, Passacaglia** · [Jousi](samples/Walton-B.mp3) (30 s). Synteesiä ohjaa alkuperäisesityksestä mitattu sävelkorkeus ja voimakkuus. Alkuperäinen äänite ei ole repossa.

### 0.3.0 · Sointinäytteet

[sointu](samples/jousi-sointu.mp3) · [sello](samples/jousi-sello.mp3) ·
[dynamiikka](samples/jousi-dynamiikka.mp3) · [hartsi](samples/jousi-hartsi.mp3) ·
[lasi](samples/jousi-lasi.mp3)

Näytteiden sisältö ja tekotapa: [docs/mittaukset.md](docs/mittaukset.md#kuuntelunäytteet).

## Mitä 0.5.0 toi

- **Mitattu sellon runko** (`resonance`): 135 resonanssia, jotka on sovitettu Iowan sellonäytteistä erotettuun kopan vasteeseen. Ääni kulkee rungon läpi eikä enää saa sitä pelkkinä osasävelten painoina, joten osasävelten vaiheet hajoavat ja vibrato liikuttaa niitä resonanssien yli. Tämä poistaa sahalaitamaisen pörinän.
- **Jousen lähdespektri kielen ja voimakkuuden mukaan**, erotettu samoista äänitteistä. Matalilla nuoteilla on enintään 80 osasäveltä (ennen 40).
- **Jousen suhina** kuuluu myös suoraan, ei vain rungon läpi.
- Presetit **Cello Solo** ja **Cello Section**. Vanhat yksitoista soivat täsmälleen kuten ennen (`resonance` = 0).
- `jousi_render --score`: yksiääninen fraasi sidonnoilla ja dynamiikalla tekstitiedostosta.
- Tarkemmin: [moottori](docs/moottori.md#mitattu-runko-resonance), [mittaukset](docs/mittaukset.md#mitattu-runko-050).

## Mitä 0.4.0 toi

- **Cello Dark** ja **Cello Carry** ovat kaksi sooloselloasetusta. Kokeile samaa matalaa C:tä molemmilla. Säädä rungon vaikutusta parametrilla `depth` ja matalien resonanssien painotusta parametrilla `focus`.
- **`legato(from, to, velocity)`** siirtää jo soivan äänen toiselle sävelelle. Sormi vaihtuu ja jousi jatkaa samaa vetoa. Tavallinen `noteOn` käynnistää edelleen uuden äänen.
- [Mittausohjeella](docs/mittaukset.md#soolosellon-vertailu) voit kokeilla molempia asetuksia yksittäisellä C2-sävelellä.

## Mitä 0.3.0 toi

- **Sointi on sovitettu vertailuäänitteisiin.** Yläsävelten määrä vastaa nyt Iowan sello- ja
  viuluäänitteitä, ja soittovoimakkuus muuttaa sointia eikä vain tasoa.
- **`grain` kuuluu.** Hartsikohina ja aaltoputki kulkevat rungon läpi ja saavat saman värin kuin sävel.
- **Lineaarinen lähtö.** Kyllästyksen tilalla on rajoitin, joka ei koske tavalliseen sointuun.
  Taso on 7–8 dB korkeampi.
- **Yhdestä neljään soittajaa per ääni** ja leveä stereokuva. Soolo on keskellä.
- **Puolet kevyempi soittaja**, `setPitchBend`, `setSustain`.
- Presetien arvot ovat ennallaan, mutta ne soivat eri tavalla kuin 0.2.0:ssa.

Viritys on tehty mittauksilla, ei vielä korvalla. Tarkemmin: [kehityspäiväkirja](docs/DEVLOG.md).

## Moottori lyhyesti

- 12 äänen polyfonia, 1–4 virtuaalista soittajaa jokaiselle äänelle.
- Sävelkorkeuteen lukittu harmoninen synteesi (40 osasäveltä, mitatulla rungolla enintään 80), epälineaarinen
  jousikontaktin aaltoputki ja kitkakohina.
- Säätimet: runko (sello–viulu), jousen paine, nopeus ja paikka, rouheus, epävakaus, elämä, vibrato,
  ensemble, leveys, alku, loppu, taso, kitkan ote, jousenvaihto sekä sellon rungon syvyys ja painotus.
- Yhdeksäntoista presetiä tiedostossa [`include/jousi/Presets.hpp`](include/jousi/Presets.hpp).
- Ei muistinvarausta, lukkoja eikä I/O:ta `prepare`-kutsun jälkeen. Ei viivettä.

Kaavat, parametrit ja rajat: [docs/moottori.md](docs/moottori.md).

## Kääntäminen ja testit

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Ilman CMakea:

```sh
g++ -std=c++17 -O3 -Iinclude src/Engine.cpp tests/engine_tests.cpp -o jousi_tests && ./jousi_tests
```

Testit (121 tarkistusta) ajetaan myös GitHub Actionsissa Linuxilla ja Windowsilla.

## Renderöinti ja mittaus

```sh
# 32-bittinen stereo-WAV: preset, nuotit, voimakkuus, pito ja häntä sekunteina
build/jousi_render sointu.wav --preset "Warm Quartet" --notes 48,55,60,64,67 --stagger 0.7 --hold 10 --tail 4 --vel 0.7
# yksiääninen fraasi tiedostosta (rivit: n alku loppu midi voimakkuus, v aika voimakkuus)
build/jousi_render soolo.wav --preset "Cello Solo" --score tools/fraasi.txt --tail 2.5
# yksittäisen säätimen muutos
build/jousi_render lahella.wav --preset "Rosin Close" --notes 55 --set grain=1 --set bite=0.85

# moottori vertailuäänitteitä vasten (numpy, scipy, ffmpeg)
python tools/measure_engine.py build/jousi_render docs/engine_metrics.csv
# kuuntelunäytteet uudelleen
python tools/make_samples.py build/jousi_render samples
```

## Käyttö koodista

```cpp
#include "jousi/Engine.hpp"
#include "jousi/Presets.hpp"

auto engine = std::make_unique<jousi::Engine>();   // noin 1,6 Mt
engine->setParameters(jousi::presets[4].parameters);
engine->prepare(48000.0);                           // 32–96 kHz
engine->noteOn(60, 0.8f);                           // MIDI 28–96
engine->process(left, right, frames);
```

Kutsu kaikkia metodeja samasta audiosäikeestä.

## Dokumentaatio

Kaikki dokumentit ja se, mihin mikin asia kirjataan: [docs/README.md](docs/README.md).

- [Moottorin nykytila](docs/moottori.md)
- [Mittaukset](docs/mittaukset.md)
- [Tiekartta ja avoimet asiat](docs/tiekartta.md)
- [Kehityspäiväkirja](docs/DEVLOG.md)
- [Vertailuäänitteiden analyysi](docs/reference-analysis.md)

Viiteaineistona käytetään University of Iowan vapaasti käytettäväksi tarkoitettuja Musical Instrument
Samples -testiääniä. Niitä ei sisällytetä repoon eikä moottoriin. Lisenssivalinta omalle moottorille
on projektin omistajan päätettävä.

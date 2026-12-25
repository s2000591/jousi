# Jousi

Kokeellinen, kokonaan synteettinen jousisoitinpadien moottori. Ei PCM-näytteitä eikä valmista kappalegeneraattoria. Tavoitteena on lähellä kuullun jousen rouheus, orgaaninen elävyys sekä viulu- ja sellomaisten sointien jatkuva välimuoto.

## 0.1.0 – DSP-prototyyppi

- Itsenäinen C++17-ydin, 12 äänen polyfonia, kaksi virtuaalista soittajaa jokaiselle äänelle.
- Sävelkorkeuteen lukittu harmoninen synteesi ja epälineaarinen jousikontaktin aaltoputki.
- Jousen paine, nopeus, sijainti, kitkarouheus, epävakaus, elämä, vibrato, runkomorfaus ja stereoleveys.
- Seitsemän alustavaa preset-asetusta: `include/jousi/Presets.hpp`.
- Ei riippuvuuksia JUCE:sta; ei vielä VST3- tai standalone-käyttöliittymää.

## Kääntäminen ja testit

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Vaihtoehto ilman CMakea:
```sh
g++ -std=c++17 -O3 -Iinclude src/Engine.cpp tests/engine_tests.cpp -o jousi_tests
./jousi_tests
```

Käyttö: `Engine::prepare(sampleRate)`, `setParameters`, `noteOn`, `noteOff` ja `process(left, right, frames)`. Ydintä käytetään samasta audiothreadista; mahdollinen host-tason säätimien välitys toteutetaan erikseen. Moottorin tuettu näytteenottotaajuus 32–96 kHz, MIDI 36–96.

## Dokumentaatio

- [Aineisto, analyysimenetelmät ja mittaustulokset](docs/reference-analysis.md)
- [Synteesimoottorin rakenne, parametrit ja seuraavat kokeet](docs/engine-design.md)
- [Yksittäisten nuottien mittaukset](docs/reference_metrics.csv)
- [Viiteaineiston lähteet ja tarkistussummat](docs/reference_manifest.csv)

Viiteaineistona käytetään University of Iowan vapaasti käytettäväksi tarkoitettuja Musical Instrument Samples -testiääniä. Näytteitä ei sisällytetä repoon eikä moottoriin. Lisenssivalinta omalle moottorille jätetään projektin omistajalle.

# Jousi

[Kehityspäiväkirja – toteutukset, perustelut, kokeet ja avoimet kysymykset](docs/DEVLOG.md)

Kokeellinen, kokonaan synteettinen jousisoitinpadien moottori. Ei PCM-näytteitä eikä valmista kappalegeneraattoria. Tavoitteena on lähellä kuullun jousen rouheus, orgaaninen elävyys sekä viulu- ja sellomaisten sointien jatkuva välimuoto.

## 0.2.0 – jousen kosketus

Vertaa samalla soitolla presettejä **Rosin Close** ja **Rosin Contact**. Ensimmäinen käyttää alkuperäistä mallia. Jälkimmäisessä kitkan purkaukset seuraavat kielen ja jousen välistä pitoa, ja jousenvaihdossa paine hellittää ennen seuraavaa vetoa. **Fraying Hair** ja **Fraying Contact** antavat voimakkaamman vertailuparin. Pidä yhtä ääntä pohjassa ainakin kuusi sekuntia, jotta ehdit kuulla suunnanvaihdon.

- `bite` (0–1) siirtää kitkarahinan ajoitusta perussävelen kierrosta aaltoputken omiin luistoihin. `grain` vaikuttaa edelleen kitkakerroksen tasoon.
- `bowChange` (0–1) säätää jousen hidastumista, paineen hellitystä ja vedon alun lyhyttä tarttumista.
- Molemmat uudet säätimet ovat oletuksena nollassa. Alkuperäisten seitsemän presetin järjestys ja säädöt säilyvät. Kun 12 äänen raja ylittyy, korvattava ääni vaimenee lyhyesti myös vanhoissa asetuksissa.

### Moottori

- Itsenäinen C++17-ydin, 12 äänen polyfonia, kaksi virtuaalista soittajaa jokaiselle äänelle.
- Sävelkorkeuteen lukittu harmoninen synteesi ja epälineaarinen jousikontaktin aaltoputki.
- Jousen paine, nopeus, sijainti, kitkarouheus, epävakaus, elämä, vibrato, runkomorfaus ja stereoleveys.
- Yhdeksän asetusta löytyy tiedostosta `include/jousi/Presets.hpp`.
- Itsenäinen kirjasto toimii ilman JUCEa. VST3 ja erillissovellus puuttuvat vielä.

## Kääntäminen ja testit

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Ilman CMakea testit voi kääntää suoraan GCC:llä.

```sh
g++ -std=c++17 -O3 -Iinclude src/Engine.cpp tests/engine_tests.cpp -o jousi_tests
./jousi_tests
```

Kutsu aluksi `setParameters` ja `Engine::prepare(sampleRate)`. Käytä sitten metodeja `noteOn`, `noteOff` ja `process(left, right, frames)` samasta audiosäikeestä. Välitä myös säätimien muutokset tämän säikeen kautta. Moottorin tuettu näytteenottotaajuus 32–96 kHz, MIDI 36–96.

## Dokumentaatio

- [Versio 0.2.0 ja toistettava vertailu](docs/contact.md)
- [Aineisto, analyysimenetelmät ja mittaustulokset](docs/reference-analysis.md)
- [Ensimmäisen version rakenne ja parametrit](docs/engine-design.md)
- [Yksittäisten nuottien mittaukset](docs/reference_metrics.csv)
- [Viiteaineiston lähteet ja tarkistussummat](docs/reference_manifest.csv)

Viiteaineistona käytetään University of Iowan vapaasti käytettäväksi tarkoitettuja Musical Instrument Samples -testiääniä. Näytteitä ei sisällytetä repoon eikä moottoriin. Lisenssivalinta omalle moottorille jätetään projektin omistajalle.

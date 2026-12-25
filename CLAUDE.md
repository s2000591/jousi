# Jousi: ohjeet koodia tai dokumentteja muuttavalle

Lue ensin [docs/README.md](docs/README.md): siinä kerrotaan, mikä dokumentti on mitäkin varten.

- **Mittaa ennen kuin väität.** Soinnista, tasoista tai kuormasta ei kirjoiteta mitään, mitä ei ole
  ajettu. `ctest` ja `python tools/measure_engine.py build/jousi_render` ajetaan aina, kun
  moottoriin kosketaan. Jos jotain ei voitu tarkistaa (esimerkiksi kuuntelu), se sanotaan suoraan.
- **Dokumentit kulkevat koodin mukana.** Samassa muutoksessa päivitetään
  [docs/moottori.md](docs/moottori.md) (nykytila), [docs/mittaukset.md](docs/mittaukset.md) (jos sointi
  tai tasot muuttuivat) ja [docs/DEVLOG.md](docs/DEVLOG.md) (mitä, miksi, mitä jäi auki). Vanhentunutta
  tekstiä ei jätetä nykytilan kuvaukseen.
- **Työtapa:** omistajan ideoita ei toteuteta heti, vaan ne kirjataan
  [docs/tiekartta.md](docs/tiekartta.md):aan ja toteutetaan vasta luvalla. Bugit saa korjata heti.
- **Haarat:** työ tehdään omassa haarassa ja tuodaan pull requestina. `main`iin ei kosketa ilman
  omistajan lupaa.
- **Versio:** `CMakeLists.txt`, README ja DEVLOG pidetään samassa numerossa.
- **Moottori pysyy itsenäisenä:** C++17, ei ulkoisia riippuvuuksia, ei muistinvarausta, lukkoja tai I/O:ta
  `prepare`-kutsun jälkeen.
- **Kieli:** dokumentit suomeksi, koodin kommentit englanniksi.
- **Ääni:** repoon ei lisätä äänitiedostoja muualle kuin `samples/`-kansioon (lyhyet MP3:t, tehdään
  `tools/make_samples.py`:llä). Vertailuäänitteitä ei commitoida.

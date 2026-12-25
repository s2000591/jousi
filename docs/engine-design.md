# Synteesimoottori 0.1.0 – ensimmäinen tutkimusprototyyppi

> **Historiallinen kuvaus versiosta 0.1.0.** Osa luvuista ja rajoituksista ei enää päde. Nykytila: [moottori.md](moottori.md), muutokset: [DEVLOG.md](DEVLOG.md).

## Suunnittelutavoite

Realistinen jousen läsnäolo, ei yksinomaan perinteisen soittimen korvaaminen. Pitkä padin sävel saa kehittyä ja elää myös ilman jatkuvaa MIDI-ohjausta. Ei sampleja, ei wavetableista kopioituja ääniaaltoja, ei reverbillä peiteltyä kliinistä oskillaattoria.

```
MIDI note / velocity
  └─ 12-voice allocator
      ├─ Player A ─┐
      └─ Player B ─┤  own drift, bow cycles, vibrato,
                   │  body-coloured partials + friction interaction
                   └─ envelope, equal-power pan → stereo sum → DC blocker → soft output
```

### 1. Sävelen runko

Jousen aiheuttaman stick-slip-liikkeen yksinkertaistettu jaksollinen yläsävelmalli. Korkeiden harmonisten määrä ja kaltevuus riippuvat painalluksesta, jousen sijainnista, runkomorfista sekä soittovoimakkuudesta. Jousen sijainti muuttaa pehmennetyn comb-vasteen kohtia; tasto antaa pyöreämmän, ponticello terävämmän soinnin. Runko on leveiden analyyttisten resonanssien joukko, ei konvoluutio eikä sovitettu oikean soittimen impulssivaste. Harmoniset painot päivittyvät 48 näytteen välein (interpoloidaan), joten vibraton aikana liikkuva yläsävel osuu eri osaan rungon resonanssia.

### 2. Epälineaarinen jousikontakti

Kaksi fractional delay -haaraa kuvaa matkaa kontaktista tallaan ja satulaan ja takaisin. Haarat heijastavat nopeusaallon vastakkaismerkkisenä ja vaimentavat korkeita taajuuksia. Jousen suhteellinen nopeus vallitsevaan kielen nopeuteen nähden ohjaa kitkakäyrän kytkentää; staattisen ja liukuvan kitkan välille muodostuu jyrkkä jatkuva transitio. Ulkopuolista pientä mikrovärinää syntyy erityisesti liukuvassa vaiheessa. Tämä on karkea, normalisoitu fysikaalisesti inspiroitu aaltoputki, ei SI-yksiköissä validoitu malli. 2x sisäinen näytteenottotaajuus, lineaarinen viiveinterpolaatio, kahden alinäytteen keskiarvo ulos; tätä ei pidä kutsua täydelliseksi anti-alias-suodatukseksi.

Jaksollinen kerros pitää sävelen vakaana myös silloin, kun kitkan aaltoputki alkaa käyttäytyä epäsäännöllisesti. Aaltoputken osuus on pieni ja grain/wildness-ohjattu. Tämä oli tietoinen padikelpoisuuden ja fysikaalisen tarkkuuden kompromissi. Varsinaisista akustisista mittauksista ei ole vielä sovitettu aaltoputken kitkavoimia.

### 3. Hartsin ja jousikarvojen likimääräinen tekstuuri

Soittajakohtainen hitaasti muuttuva kitkan tila, kontaktitilan vaihtelu ja mikroajoituksen slipTarget vaihtuvat epäsäännöllisesti. Jaksollisen liukuvaiheen ympärillä kohinapulssi vahvistuu; se ei ole tasaisesti soiva white noise. Värinä vaikuttaa myös tonal layerin ylä-ääniin. Wildness voi saada yläsävelet ja kontaktin käyttäytymään ärhäkkäämmin ilman että perussävel karkaa hallitsemattomasti.

### 4. Pitkä sointi, soittajat ja tilakuva

Kaksi soittajaa per ääni. Jousen noin usean sekunnin mittaiset vedot muuttavat satunnaistetusti paineen, nopeuden ja äänenvoimakkuuden tilaa; suunnanvaihdoksen ympärillä pienempi paine. Tämä on virtuaalinen jousenkierto, ei todellinen merkkisuuntaansa vaihtava mekaaninen jousi. Jokaisella soittajalla on oma värinä, virepoikkeama, drift ja stereosijainti, eikä vaihtelua synkronoida yhteiseen LFO:hon. Ensemble- ja Width-säätimet erikseen. Width 0 antaa kanaviin identtisen signaalin. Ei stereoviivettä, reverb-kaikua tai HRTF:ää.

## Parametrit

| Säätö | Merkitys |
|---|---|
| Body | 0 sello, 1 viulu, jatkuva morfaus |
| Pressure | jousen tarttumisen voimakkuus ja yläsävelet |
| Speed | virtuaalisen jousivedon nopeus ja energia |
| Position | tasto → ponticello |
| Grain | jousen kontaktirouheus / mikroluistot |
| Wildness | epälineaarinen epävakaus ja luiston vaihtelu |
| Life | hidas, autonominen soittajan liike |
| Vibrato | määrä (myös rungon spektri vaihtuu) |
| Ensemble | toisen soittajan määrä ja erillinen hienovire |
| Width | soittajien panoroinnin leveys |
| Attack / Release | sekunteina |
| Gain | kokonaistaso, suojattu pehmeällä kyllästyksellä |

Presetit ovat lähtökohtia, eivät kuulonvaraisesti viimeisteltyjä.

## Toteutuksen rajat ja testit

- C++17, ei ulkoisia runtime-riippuvuuksia, per-voice kiinteät puskurit. Ei lukkoja, allokointia tai tiedostojen lukemista per-sample prosessissa.
- 12 ääntä, 2 soittajaa per ääni. NoteOn valitsee vapaan, hiljaisimman vapautetun tai vanhimman äänen; uudelleenallokointi voi klikata 12 äänen ylittyessä, erillinen voice-steal-fade vielä puuttuu.
- Suunniteltu 32–96 kHz host-taajuudelle ja MIDI 36–96. Ei MPE, ei pitch bend, ei sustain-pedaali, ei host-muistia. Sama sävel voidaan soittaa päällekkäin; note-off vapauttaa kaikki saman numeron äänet.
- Parametrit tasoitetaan ~35 ms aikavakiolla. setParameters kutsutaan audiothreadissa. Gainit rajataan ja DC poistetaan. Antaa rajatun ulostulon (ei lookahead-limiter). NaN/Inf-syötöt suodatetaan.
- 50/50 testit läpäisty: neljä näytteenottotaajuutta, eri MIDI-alueet, harmonisen korkeuden ja stereon käyttäytyminen, kontrollimuutos, determinismi, vapautuminen, ääntenvarastus, kaikkien presettien äänenvoimakkuus. Mittaukset ovat synteettisiä yksittäisiä testisignaaleja ja numeroita; ei sävellettyä musiikkia eikä kuulonvaraista kuuntelutestiä.
- Linux C++-kääntäjällä ajettu. CMake-konfiguraatio mukana, mutta paikallisessa ympäristössä CMake puuttuu. Windows/VST3 ei ole testattu.

## Mielenkiintoiset seuraavat kokeet

1. Kontrolloitu sul ponticello / sul tasto -mittaussarja, jousikontakti erillisellä mikillä. Kalibroi grain/wildness erikseen pitch- ja kohinaenergioiden perusteella.
2. Jousen kitkan hystereesi ja "hartsin lämpötila": liukuvaiheen kestosta ja edellisen vedon historiasta riippuvat tarttumisrajat. Tavoitteena hitaasti kehittyvät kitkaryöpsähdykset.
3. Kaksi eri kieltä, sama runko: sympaattinen resonanssi ja energianvaihto, ei uusia soivia MIDI-nuotteja omavaltaisesti. Värähtelyn seurauksena syntyvää heikkoa yliääniväreilyä kielten välillä.
4. Muuntuva jousikarvojen määrä/kontaktileveys. Hyvin kapea, metallinen rajapinta tai leveä pehmeä jousi, ei pelkkä LP-filtteri.
5. Jos fysikaalisen kerroksen raakakäyttäytyminen osoittautuu tarpeeksi vakaaksi, kokeile suurempaa aaltoputken osuutta ja erillistä resonanssirunkoa sekä parempaa desimaatiota. Vertaa dry-soittotuntumaan ennen lisäefektejä.
6. VST3- ja standalone-wrapper, automaatio, preset-selain, aftertouch/modwheel, matalan viiveen audition sekä oikea kuuntelutestaus.

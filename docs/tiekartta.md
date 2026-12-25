# Jousi – tiekartta ja avoimet asiat

Tähän kirjataan, mitä seuraavaksi voisi tehdä ja mikä odottaa päätöstä. Ideoita ei toteuteta suoraan
tästä listasta, vaan vasta kun projektin omistaja antaa luvan. Valmistunut työ siirtyy
[kehityspäiväkirjaan](DEVLOG.md).

## Odottaa omistajan päätöstä

1. **Kuuntelu ja 0.3.0:n hyväksyntä.** Viritys on tehty mittauksilla. Kuuntelukysymykset ovat
   [DEVLOG.md](DEVLOG.md):n 0.3.0-merkinnässä. Vastausten mukaan säädetään velocityn kerrointa,
   `grain`-tasoa ja ensemblen leveyttä.
2. **Presetien viimeistely korvalla.** Yhdeksän ensimmäisen asetuksen arvot ovat 0.1.0:sta ja 0.2.0:sta, ja moottori lukee ne nyt eri
   tavalla. Etenkin Glass Bridge ja Fraying-parit ovat muuttuneet paljon.
3. **`main`-haara.** `main` sisältää vain README:n. Työ on haaroissa `dsp/jousi-first-engine` →
   `kehitys/jousi-kontakti` → `kehitys/jousi-kirkkaus` → `kehitys/jousi-sidonta`. Päätettävä, yhdistetäänkö ne mainiin.
4. **Plugin-kuori** (VST3 ja erillissovellus, JUCE). Päätettävä: nimi ja tunnisteet, käyttöliittymä,
   käytetäänkö kirjastoa (kaiku, chorus, SafetyChain), mihin mod wheel ja aftertouch kytketään
   (ehdotus: mod wheel → `vibrato`, aftertouch → `pressure`).
5. **Lisenssi.**
6. **Sidonnan kuuntelu (0.4.0).** Vertaa Cello Darkia ja Cello Carrya etenkin C2–G2-vaihdossa.
   Kuuluuko matalassa pitkässä vedossa vielä liian nopea tummuminen tai voimakkuushyppy?

7. **Mitatun rungon kuuntelu (0.5.0).** Kysymykset ovat [DEVLOG.md](DEVLOG.md):n 0.5.0-merkinnässä.
   Jos uusi runko on parempi: poistetaanko vanha formanttimalli ja `depth`/`focus`, ja siirretäänkö
   vanhat presetit uudelle rungolle?
8. **`samples/Walton-A.mp3` GitHubin välimuistissa.** Kaupallisen äänitteen ote on poistettu haaroista ja
   niiden historiasta (25.12.2026, haarat `kehitys/jousi-sidonta` ja `kehitys/jousi-runko` kirjoitettu
   uudelleen). Vanha commit `a6a3cd1` voi silti näkyä GitHubissa suoralla osoitteella ja PR 3:n ja 4:n
   historiassa. Varma poisto: pyyntö GitHubin tuelle tai repon poisto ja uudelleenluonti.

## Moottorin tunnetut puutteet

- **Osasävelten katto.** Mitatulla rungolla 80 (C2: 5,2 kHz). Vanhalla mallilla 40: matalimmat nuotit rajautuvat (C2: 2,6 kHz). Vaihtoehdot: lisää osasäveliä
  mataliin nuotteihin (kuorma kasvaa), tai yläpää kohinalla tai aaltoputkella.
- **Dynamiikan määrä on kiinteä.** Velocityn vaikutus sointiin on sovitettu äänitteisiin. Padikäyttöön
  voi sopia säädin, jolla vaikutusta pienennetään.
- **Viulun painopiste** jää äänitteitä matalammalle (801 / 951 Hz mf). Runkotaulukkoa voi tarkentaa,
  jos saadaan aineistoa, josta yksittäisten osasävelten tasot voi sovittaa.
- **Rajoitin ilman ennakointia.** Plugin-kuoressa voi käyttää kirjaston SafetyChainia sen perässä tai
  tilalla.
- **Aaltoputkikontakti on suurin kuluerä** (2× ylinäytteistys, kaksi jakolaskua näytteelle).
- **Ohjausväli on näytteinä**, ei aikana. 96 kHz:llä hitaat arvot päivittyvät tiheämmin.
- **Paine 0** ei anna pitoa lainkaan, ja aaltoputki on silloin hiljaa.

## Ideat ja kokeet (ei toteutuslupaa)

- Sointivärien jatkokoe. Testaa erilliset osasävelkohtaiset jälkikaiut
  ja takarivien monoyhteensopivuus. Ensimmäinen toteutus on kuvattu
  [moottorissa](moottori.md#sointivärit).
- Lähimikitetty vertailuaineisto, jossa jousen nopeus, paine ja paikka tunnetaan
  ([Good-Sounds](https://www.upf.edu/web/mtg/good-sounds), [IWK: The Bowed String](https://iwk.mdw.ac.at/the-bowed-string/)).
  Tällä voisi kalibroida kontaktin ja kohinan, joita nykyinen aineisto ei mittaa.
- Jousen suunnan etumerkki ja hartsin hitaampi muisti (0.2.0:n avoin koe).
- Sympaattinen resonanssi kielten välillä.
- Jousikarvojen määrä tai kontaktin leveys omana säätimenään.
- Soittajan säädöt sidonnalle, vibraton viiveelle ja aksenteille. Äänettömillä ohjauskoskettimilla
  voisi pyytää uuden vedon tai painottaa seuraavaa säveltä. Ohjausten erottelu soivista äänistä
  sekä mahdollinen ennakointi kuuluvat tulevan MIDI-tulkinnan suunnitteluun.
- MPE: nuottikohtainen paine ja paikka.
- Pizzicato, tremolo, col legno.
- Huone tai varhaiset heijastukset plugin-kuoreen (kirjaston kaiut). Kuiva runko sykkii kuten kaiuttomassa
  huoneessa äänitetty sello; salissa äänitetyn soinnin loppuosa tulee tilasta.
- Viulun ja alttoviulun oma mitattu runko (Iowan viulunäytteet saa samalla latausskriptillä).
- Rungon mittauksen ja taulukon generoinnin skriptit repoon (nyt mukana on vain valmis taulukko).

Vanhemmat koeideat: [engine-design.md](engine-design.md), kohta "Mielenkiintoiset seuraavat kokeet".

# Jousi – tiekartta ja avoimet asiat

Tähän kirjataan, mitä seuraavaksi voisi tehdä ja mikä odottaa päätöstä. Ideoita ei toteuteta suoraan
tästä listasta, vaan vasta kun projektin omistaja antaa luvan. Valmistunut työ siirtyy
[kehityspäiväkirjaan](DEVLOG.md).

## Odottaa omistajan päätöstä

1. **Kuuntelu ja 0.3.0:n hyväksyntä.** Viritys on tehty mittauksilla. Kuuntelukysymykset ovat
   [DEVLOG.md](DEVLOG.md):n 0.3.0-merkinnässä. Vastausten mukaan säädetään velocityn kerrointa,
   `grain`-tasoa ja ensemblen leveyttä.
2. **Presetien viimeistely korvalla.** Arvot ovat 0.1.0:sta ja 0.2.0:sta, ja moottori lukee ne nyt eri
   tavalla. Etenkin Glass Bridge ja Fraying-parit ovat muuttuneet paljon.
3. **`main`-haara.** `main` sisältää vain README:n. Työ on haaroissa `dsp/jousi-first-engine` →
   `kehitys/jousi-kontakti` → `kehitys/jousi-kirkkaus`. Päätettävä, yhdistetäänkö ne mainiin.
4. **Plugin-kuori** (VST3 ja erillissovellus, JUCE). Päätettävä: nimi ja tunnisteet, käyttöliittymä,
   käytetäänkö kirjastoa (kaiku, chorus, SafetyChain), mihin mod wheel ja aftertouch kytketään
   (ehdotus: mod wheel → `vibrato`, aftertouch → `pressure`).
5. **Lisenssi.**

## Moottorin tunnetut puutteet

- **40 osasävelen katto.** Matalimmat nuotit rajautuvat (C2: 2,6 kHz). Vaihtoehdot: lisää osasäveliä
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

- Lähimikitetty vertailuaineisto, jossa jousen nopeus, paine ja paikka tunnetaan
  ([Good-Sounds](https://www.upf.edu/web/mtg/good-sounds), [IWK: The Bowed String](https://iwk.mdw.ac.at/the-bowed-string/)).
  Tällä voisi kalibroida kontaktin ja kohinan, joita nykyinen aineisto ei mittaa.
- Jousen suunnan etumerkki ja hartsin hitaampi muisti (0.2.0:n avoin koe).
- Sympaattinen resonanssi kielten välillä.
- Jousikarvojen määrä tai kontaktin leveys omana säätimenään.
- MPE: nuottikohtainen paine ja paikka.
- Pizzicato, tremolo, col legno.

Vanhemmat koeideat: [engine-design.md](engine-design.md), kohta "Mielenkiintoiset seuraavat kokeet".

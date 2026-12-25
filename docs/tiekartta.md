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

### Epätodelliset jouset ja kevyempi jousisto

Kokeiltavat liu’ut 0–100 %. Nollassa vertailukohtana on kuiva 0.7.0.
Sävelten alut, pohjasävel ja soittajan painotukset pidetään tunnistettavina.
Vertaa samalla syötteellä ja tasaa kuunteluvoimakkuus.

- **Lasittuminen.** Anna ylimpien osasävelten jatkaa sointia jousen paineen
  jo hellittäessä. Aloita oktaaveista (2, 4, 8). Ääriasennossa lyhyt veto
  jättää lasisen jäljen. Rajaa häntä äänen vaihtuessa.
- **Kurkkulaulu.** Liikuta kahta leveää korostusta osasävelten yli jousen
  nopeudella ja paineella. Eri ryhmät avaavat vokaalin eri tahtiin.
  Säilytä alimmat osasävelet ja rajaa korostusten yhteisvahvistus.
- **Kimmellys.** Anna soinnun yhteisten yläsävelten nousta hetkeksi esiin.
  Laske lähekkäiset taajuudet sävelpareista nuottitapahtumissa. Päivitä myös
  sidonnan ja pedaalin vaihtuessa. Käytä pehmeää taajuusrajaa ja lyhyttä
  muistia, jotta vibrato ei räpsytä korostusta.
- **Hajaantuminen.** Jaa saman sävelen soittajille eri osasävelpainotuksia.
  Perusääni pysyy koossa ja yläkerta kiertää kiinteiden istumapaikkojen
  kautta. Normalisoi osasävelkohtainen energia ryhmien yli.
- **Painottomuus.** Lykkää soinnin kirkkainta kohtaa kohti vedon loppua.
  Koskettimen vapautus voi vielä avata lyhyen, pehmeän yläsävelpilven.
  Vaienna vanha pilvi uuden harmonian tieltä.
- **Parvi.** Kasvata jousenvaihtojen, vibraton ja painehuippujen ajallista
  hajontaa. Vahva yhteinen aksentti kokoaa ryhmän hetkeksi yhteen. Sävelen
  aloitus pysyy koskettimessa ja liike syntyy pidon aikana.

Ensikoe yhdistää lasittumisen, kimmellyksen ja hajaantumisen. Vertaa
pitkää kvinttiä, tiheää sointua ja yksiäänistä sidontaa. Kuuntele myös
monona, säilyykö pohja. Mittaa muutos samoilla puskureilla kuin 0.7.0:ssa.

Kuormakokeessa pidä 16 täyttä soittajaa neljän sävelen soinnulle.
Muodosta takarivit ryhmäkohtaisista lyhyistä, hitaasti muuttuvista
viiveistä ja erillisistä sointiväreistä. Vertaa oikeisiin 32 ja 64
soittajan ajoihin erityisesti yksittäisellä äänellä, jolla kampasuodatus
ja mekaaninen huojunta paljastuvat. Mittaa CPU ja puskurien ylitykset.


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

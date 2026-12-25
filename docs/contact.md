# Jousi 0.2.0

> **Historiallinen kuvaus versiosta 0.2.0.** Osa luvuista ja rajoituksista ei enää päde. Nykytila: [moottori.md](moottori.md), muutokset: [DEVLOG.md](DEVLOG.md).

## Mitä muuttui

Uudet parametrit ovat `Parameters`-rakenteen lopussa. Aiemmat alustukset asettavat molemmat arvoon nolla. Rajat ovat 0–1 ja tasoitusaika noin 35 ms. Käynnistyksessä aseta halutut arvot ennen `prepare`-kutsua, jotta ne tulevat heti voimaan.

### Kitkan purkaukset

Ensimmäisessä versiossa kohina sai lyhyen korostuksen aina perussävelen jakson vaihtuessa. Nyt aaltoputken kontaktipisteestä luetaan molemmilla alinäytteillä pitokerroin. Pito syntyy kertoimen ylittäessä 0,66. Kun se laskee alle 0,34, syntyy luistopurkaus. Eri rajat estävät saman kynnyksen edestakaisen ylityksen muuttumisen jatkuvaksi rätinäksi.

Purkaus nostaa suodatetun kohinan tasoa lyhyesti. Vaimentumisen aikavakio vaihtelee kuorman mukaan välillä 0,36–0,90 ms. Jatkuvasti liukuvan jousen hiljainen hankaus seuraa pitokerrointa. Paineen, nopeuden ja sijainnin yhteisvaikutus muuttaa kuormaa. Lähellä tallaa nopea veto vaatii mallissa enemmän painetta saman pidon saavuttamiseksi.

`bite` säätää sekä kuormakytkentää että siirtymää alkuperäisestä kohinaverhosta kontaktin ohjaamaan verhoon. Arvolla yksi kohinapulssit seuraavat pelkästään kontaktia. Aaltoputken aalto ja rahina hiljenevät kokonaan, kun `grain` on nollassa. Sävelen perusta ja sen vire pysyvät erillisessä harmonisessa mallissa. Laajaa taajuusaluetta sisältävän rahinan määrä kannattaa sovittaa korvalla kuhunkin rekisteriin.

### Jousenvaihto

`bowChange` hidastaa jousen liikettä vedon lopussa, keventää painetta ja vaimentaa kitkan purkauksia hetkeksi. Paineen paluuseen vaikuttaa 43 ms:n aikavakiolla suodatettu tieto hidastumisesta. Sen vuoksi paluu on epäsymmetrinen ja uuden vedon alussa erottuu lyhyt tarttumisääni. Molempien soittajien liike säilyy itsenäisenä.

Kyse on nopeuden itseisarvosta. Aaltoputkessa nopeuden etumerkki ei vaihdu. Kytkennän kertoimet ovat kokeellisia. Iowan vertailuäänitteistä ei voida mitata suoraan jousipainetta tai luistojen lukumäärää.

### Polyfonia ja diagnostiikka

Uutta ääntä varten korvatun äänen viimeinen stereonäyte vaimenee 1,8 ms:n aikavakiolla. Moottori säilyttää kaksi lukua vanhaa ääntä kohden. Voimakkaasti värähtelevän aallon kulmakerroin voi edelleen muuttua vaihtokohdassa.

`Engine::contactReleases()` laskee jokaisen äänen ensimmäisen virtuaalisoittajan pidosta liukuun siirtymät kumulatiivisesti. Laskuri seuraa mallia myös silloin, kun kitkakerros on mykistetty. Lue lukema audioketjun omasta säikeestä. `reset` ja `prepare` nollaavat laskurin.

## Mittausten toistaminen

Käännä README:n ohjeella ja aja `ctest --test-dir build -V`. Testit tulostavat tunnusluvut ilman äänitiedostoja. Tässä esimerkissä käytettiin Linuxia, GCC 14.2 -kääntäjää ja Release-koontia. Pyöristys ja epälineaarisen kontaktin historia voivat vaihdella kääntäjästä toiseen.

`contactTest` käyttää Fraying Hair -asetusta, 48 kHz:n näytteenottotaajuutta, satunnaissiementä 123, MIDI-testisäveltä 60 ja voimakkuutta 0,8. Luistot lasketaan kuudelta sekunnilta. Vasemman kanavan taso ja peräkkäisten näytteiden erotuksen RMS suhteessa signaalin RMS-arvoon lasketaan viimeisiltä viideltä sekunnilta.

| Bite | BowChange | Luistoja | RMS | Erotuksen suhde |
|---:|---:|---:|---:|---:|
| 0 | 0 | 1422 | 0,03209 | 0,13384 |
| 0,85 | 0 | 4422 | 0,02997 | 0,16939 |
| 0,85 | 0,80 | 3659 | 0,02895 | 0,16287 |

Erotuksen suhde kertoo nopeiden muutosten määrästä. Se ei mittaa suoraan kitkaäänen voimakkuutta tai akustista uskottavuutta. Vertaa asetuksia myös kuunteluvoimakkuus tasattuna.

Jousenvaihdon ja kitkan ollessa käytössä testi tarkistaa lisäksi perustaajuuden 32, 48 ja 96 kHz:n näytteenottotaajuuksilla. Polyfoniatesti automatisoi molemmat säätimet 12 äänen kuormalla. Erillisessä jatkuvuustestissä kaikki 12 paikkaa vaihdetaan kahdesti saman näytevälin aikana. Rosin Contact -asetuksen kanavien suurin muutos vaihtokohdassa oli tässä ajossa noin 0,000060.

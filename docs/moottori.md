# Jousi – moottorin nykytila (0.13.0)

Tämä tiedosto kuvaa, miten moottori toimii **nyt**. Kun koodi muuttuu, tämä päivitetään samassa
muutoksessa. Miksi asiat päätyivät näin, lukee [kehityspäiväkirjassa](DEVLOG.md). Mittaukset ovat
tiedostossa [mittaukset.md](mittaukset.md).

Koodi: [`include/jousi/Engine.hpp`](../include/jousi/Engine.hpp), [`src/Engine.cpp`](../src/Engine.cpp),
presetit [`include/jousi/Presets.hpp`](../include/jousi/Presets.hpp).

## Soittotavat

Bass ja viola painottavat kielimallin säteilyä mitattujen oktaavikaistojen mukaan.
Stemmajako käyttää näitä värejä automaattisesti. Pizzicato muuttaa aluketta,
vaimenemista ja yläpäätä. Tremolo ja spiccato moduloivat voimakkuutta
jousen nopeuden tahdissa, mute tummentaa ja hairs lisää lyhyitä kitkapulsseja.
Slide pidentää legatoa ja lisää kitkaa siirtymään. Mic siirtää kuuntelupaikkaa,
distance vaimentaa yläpäätä ja tuo varhaisia heijastuksia.

Sleepwalk palaa ajoittain kohti edellistä säveltä. Contagion välittää vibratoa
ja virettä vasemmalta naapurilta, hysteria välittää levottomuutta neljän
stereosektorin kautta. Ghosts kierrättää vaimenevaa 323 ms stereokaikua.
Aging lisää Patinaa ja vaimennusta 14 sekunnissa, horror kasvattaa vibratoa,
tallapainotusta ja Kakofoniaa.

JUCE-kuori käyttää yhtä soittajaryhmää säveltä kohti. Laiteviiveen lisäksi
suodinpolun viive on aina 31 näytettä. Presetit lataavat moottorin lähtöarvot.
Isännän tallennustila sisältää parametrit, CC-sidokset ja lukot. Quality
rajoittaa osasävelmäärän 12–40:een tai koppamallissa 12–80:een.

## Orkesteri

Kaikki uudet Parameters-säätimet toimivat välillä 0–1 ja alkavat nollasta.
Orchestra jakaa sävelet korkeusjärjestyksessä kontrabasson, sellon,
alttoviulun ja viulun paikoille. Ryhmät ovat yhteisen kielimallin
muunnelmia. Runko, jousen nopeus, kosketuskohta, syvyys ja panorointi
liukuvat tehtävän vaihtuessa. Yksittäisen äänen paikka määräytyy rekisteristä.
MIDI-alue on 28–96. Ääniä ei tuplata oktaaveihin.

- intonation lähentää intervalleja puhtaisiin suhteisiin alimman pohjassa olevan sävelen mukaan.
- leader ohjaa saman sävelen soittajien jousenvaihtoja ensimmäisen soittajan mukaan ja porrastaa alukkeita.
- independence vähentää seuraamista ja lisää ajoitus- ja vire-eroja.
- cacophony hajottaa alukkeita ja jousen liikettä. Yli 43 %:ssa muut kuin kunkin sävelen ensimmäinen soittaja liukuvat myös naapurinuotteihin, enintään noin kolme puolisävelaskelta. Käytä ensemble-arvoa 1.
- fatigue hidastaa vetoa ja laskee painetta sekä virettä 24 sekunnin aikana sävelen alusta.
- gravity taivuttaa yläsävelten vaiheita viidellä jousen liikkeeseen sidotulla nopeudella.
- memory pidentää vapautuneiden äänten häntiä ja nostaa niitä uudelleen yhteisten osasävelten perusteella niin kauan kuin ääni on aktiivinen.
- sympathy syöttää summasta energiaa 16 vaimenevaan avoimen kielen resonanssiin. Painettu sama sävel sulkee herätteen.
- timeSlip muuttaa soittajien jousen, vibraton ja nauhan etenemisnopeutta.
- decayNoise sekoittaa kohinaa ja kohinamoduloituja harmonisia sävelen voimakkuuden mukaan.
- freeze pysäyttää jousen vaiheen, vibraton, Patinan huojunnan ja hitaan satunnaisliikkeen. Kieli soi ja reagoi koskettimiin edelleen.

### Reititys

Performance::route(lähde, kohde, syvyys) asettaa yhden yhteyden välille −1…1.
Nolla purkaa sen. Matriisi säilyy prepare-kutsussa. Renderöijässä
`--route direction x .5` voidaan yhdistää muihin reitteihin.

| Lähde | Arvo |
|---|---|
| vibrato, direction | Soittajien painotettu vibrato ja jousen suunta, kaksisuuntaisia |
| synchrony | Jousivaiheiden yhteisen vektorin pituus |
| dissonance | Soinnun suurin intervalliluokalle annettu karheusarvo |
| chaos | Pehmennetty logistinen kuvaus, kaksisuuntainen |
| pressure, spread | Jousikuorma ja virehajonta |
| cc1, cc11 | Isännän Performance::midiCC(numero, arvo) välillä 0–127, normalisoitu |

Kohteet ovat x, y, res, drive, mix ja shift. Shiftin syvyys 1 vastaa
kahta oktaavia. Reitit summataan ja pehmennetään 18 ms aikavakiolla.
Kohteet vaikuttavat valittuun Z-plane-malliin. MIDI-laitteen syötteen
välittää isäntäohjelma.

## Modulaatiot

Performance lisää 16 näytteen välein zPressure × jousikuorma X:ään ja
zSpread × virehajonta Y:hyn perusarvon tai pyyhkäisyn päälle. Lopputulos
rajautuu välille 0–1. Syvyydet −1…1, oletus 0. Y toimii malleissa 11–29.

Jousikuorma tulee kosketusmallista jousenvaihdon ja nopeuskorjauksen jälkeen.
Virehajonta on soittajien sävelkohtaisista poikkeamista laskettu painotettu
keskihajonta. Mukana ovat ryhmäkohtainen taivutus, vibrato ja Patina.
Kunkin sävelen oma nimelliskorkeus jää laskusta pois. 15 senttiä antaa
täyden ohjauksen. Paino on verhokäyrän, voimakkuuden, ryhmän vahvistuksen
ja soittajaosuuden tulon neliö. Paineen tasoitusaika on 25 ms ja vireen
80 ms. Revontulien Y-arvolla 0,5 X-liike kumoutuu symmetrian vuoksi.

## Z-plane

Performance suodattaa takarivien jälkeisen stereosumman yhdellä suodinparilla.
ZPlane.hpp sisältää Kirjaston version 6a3a2d5 tarvittavat osat omassa nimiavaruudessa.
Valitse malli valmistelussa, esimerkiksi
`section.prepare(48000,123,p,0,1,false,true,0,29)`. Mallit 0–29 saa
funktioista modelCount ja modelName. Oletus −1 ohittaa käsittelyn viiveettä.
Aktiivisena latency() on 31 näytettä myös kuivalla sekoituksella.
Renderöijä kompensoi viiveen. Isäntäsovelluksen tulee ilmoittaa se itse.

Aseta Parameters-kentät setParameters-kutsulla tai renderöijän --set-valinnalla.
zX on liike, zY toinen akseli malleissa 11–29, zMix märän osuus,
zRes resonanssi ja zDrive särö. Alue on 0–1. zHz siirtää spektriä
(20–20000 Hz, 1000 Hz säilyttää nimellistaajuudet). Päivitysväli on 16
näytettä ja pehmennyksen aikavakio noin 16 ms. Valinnainen viimeinen
prepare-argumentti vastaa --sweep-valintaa sekunteina. Positiivisella
kestolla se ohjaa X:n edestakaisin ja Y:n nollasta yhteen, minkä jälkeen
arvot pysyvät loppuasennossa. Märkä ulostulo rajataan välille −1…1.

## Patina

`Parameters::patina` on pehmennetty jatkuva säädin. Nolla ohittaa käsittelyn.
Kosketin ja soittajan numero määräävät toistettavasti nauhan lähtövaiheen,
ensimmäisen 250 ms:n voimakkuuspoikkeaman sekä alipäästön (950–3250 Hz).
Legatossa sama veto jatkuu seuraavalle korkeudelle. Ohjausjaksolla laskettu
huojunta seuraa myös jousen liikettä ja kasvaa säätimen neliössä.
Soittajan summa pehmenee amplitudin mukaan ennen panorointia. Myös
koppamallin heräte tummuu. Erillistä nauhakohinaa tai nauhan pituusrajaa ei ole.


## Sointivärit

Parametrit ovat välillä 0–1. Oletusarvo 0. Aseta ne Parameters-rakenteessa
ennen soittoa tai kutsu Performance::setParameters äänisäikeessä.
Osasävelten painot muuttuvat ennen energian tasausta. Taajuusrajat ja
perustaajuuden suora paino säilyvät. Tasaus voi muuttaa myös pohjan tasoa.

| Säädin | Kenttä | Vaikutus |
|---|---|---|
| Lasittuminen | glass | Korostaa osasäveliä 2, 4, 8 ja 16 ja pidentää vapautusta. |
| Kurkkulaulu | throat | Kaksi korostusta liikkuu jousen vaiheen, paineen ja nopeuden mukana. |
| Kimmellys | shimmer | Vahvistaa sävelparien yhteisiä yläsäveliä. |
| Hajaantuminen | scatter | Neljä kiertävää painotusta jakaa ylempiä osasäveliä soittajan sijainnin mukaan. |
| Painottomuus | floatiness | Avaus kestää noin kaksi sekuntia ja jatkuu vapautuksessa vielä kolmannessekunnin. |
| Parvi | swarm | Eriyttää jousen ja vibraton nopeuksia, virettä ja painetta. Voimakas aluke pienentää hajontaa noin 400 ms. |
| Takarivit | rear | Performance lisää stereosummaan kuusi suodatettua ja eri nopeuksilla liikkuvaa viivettä. |

Kimmellys vertaa koskettimien nimellisiä taajuuksia 16. osasäveleen asti.
Paino putoaa nollaan 1,8 prosentin erolla. Vertailu päivittyy painalluksen,
sidonnan, vapautuksen ja pedaalin muutoksissa. Yhteinen taivutus säilyttää
suhteet. Uusi painallus vaimentaa jo irrotettujen äänten pitkiä häntiä.
Lasittuminen ja painottomuus käyttävät äänen yhteistä verhokäyrää.

[BackRows](../include/jousi/BackRows.hpp) lukee 8192 näytteen puskuria
lineaarisella interpoloinnilla. Viiveet liikkuvat noin 10–46 ms:n alueella.
Kullakin on oma alipäästönsä ja stereopainonsa. Suora ääni alkaa heti.
Takarivit jakavat eturivin jousikontaktit. Engineä suoraan käytettäessä
rear-kentän käsittely kuuluu kutsujalle.

## Lava ja vyöry

Performance::prepare ottaa lopuksi valinnaiset argumentit stage ja surge.
Molemmat ovat oletuksena pois päältä. Engine::setStage asettaa ryhmän
indeksin ja ryhmien määrän ennen seuraavaa äänen alkua. Nolla ryhmää
palauttaa aiemman panoroinnin seuraaville äänille.

Lava jakaa jokaiselle ryhmälle oman sektorin vasemmalta oikealle.
Jokaisella äänen muistipaikan ja soittajan yhdistelmällä on kiinteä paikka.
Ensimmäisten neljän äänen paikat lomittuvat sektorin sisällä. Sidonta
säilyttää paikan. Uusi painallus voi saada eri paikan, jos edellinen ääni
vielä soi. Width säätää leveyttä. Yksin soittava ensimmäinen soittaja
pysyy keskellä, kun ensemble on nolla. Paikannus perustuu kanavatasoihin.

Vyöry käyttää yhteistä noin 15 sekunnin aaltoa ja noin 8,3 sekunnin
aaltoa, joka saavuttaa seuraavan ryhmän noin 1,74 sekuntia myöhemmin.
Ne liikuttavat jousen painetta, nopeutta, kosketuskohtaa, vibratoa,
kitinaa ja tasoa. Ryhmien vire ajelehtii enimmillään ±13,5 senttiä
perusvirityksen ympärillä. Kello jatkaa myös sävelen vaihtuessa.
Ohjauspäivitys tapahtuu 128 näytteen välein, ja Engine pehmentää muutokset.

## Jousisto ja soittaja

[Performance](../include/jousi/Performance.hpp) varaa muistinsa prepare-kutsussa.
Kutsu sitä ennen soittoa. Käytä yhdestä äänisäikeestä. Ryhmiä on 1–4, kullakin
oma Engine ja siemen. Yhden ryhmän oletus säilyttää presetin. Usealla ryhmällä
ensemble on 1 ja paikka määrää rungon, kontaktikohdan, nopeuden, vibraton,
nousun, vapautuksen ja vireen erot (enintään ±4,7 senttiä). Stereosumma
jaetaan ryhmämäärällä. Neljän sävelen soinnussa neljä ryhmää tuottaa
4 × 4 × 4 soitinta. Jokainen ryhmä käsittelee samat sävelet.

Soittaja on yksiääninen. Viimeinen painallus siirtää vedon uuteen säveleen.
Vanhemman koskettimen vapautus ei katkaise sitä. Uusinta, vähintään kvintin
hyppy tai yli 0,22:n voimakkuuslisä aloittaa uuden vedon. dynamics päivittää
voimakkuutta kesken vedon. Alle 550 ms:n välein sidotuissa sävelissä vibrato
pienenee. Suunta muuttaa jousen nopeutta ja kontaktikohtaa. Paineen aluke
väistyy ja vibrato kasvaa vedon aikana.

Nuottitiedostoa soittava isäntä voi kutsua anticipate-metodia joka näytteellä
ja antaa sekunnit seuraavaan säveleen sekä MIDI-numeron (−1 tauolle).
Kevennys alkaa 140 ms ennen vaihtoa tai 320 ms ennen taukoa. Suora
kosketinsoitto toimii ilman ennakkotietoa. Ohjaus päivittyy 128 näytteen välein.

## Signaalin kulku

```
noteOn / legato / noteOff / setSustain / setPitchBend
  └─ 12 ääntä (vapaa → hiljaisin vapautettu → vanhin pidetty)
      └─ 1–4 soittajaa (ensemble), jokaisella oma vire, vibrato, jousenvaihdot ja paikka stereokuvassa
          ├─ harmoninen runko: enintään 40 osasäveltä, painot jousesta ja rungosta
          ├─ aaltoputkikontakti (2× ylinäytteistys) ──┐
          ├─ hartsikohina, kitkan purkaukset ─────────┴─ rungon suodin
          └─ summa × jousenvaihdon taso
      └─ verhokäyrä × voimakkuus × panorointi
  └─ valinnaiset sellon jälkiresonanssit → mitattu runko ja jousen suhina (kun `resonance` > 0) → DC-poisto → rajoitin → ulos (stereo)
```

Sävelkorkeus tulee aina harmonisesta rungosta. Aaltoputki ja kohina tuovat pintaa, eivätkä ne voi
viedä säveltä epävireeseen.

## 1. Harmoninen runko

Jokaisella soittajalla on yksi vaihe (`phase`) ja jokaisella osasävelellä oma osoitin
(`oscSin`, `oscCos`), jota käännetään joka näytteellä kiinteällä askeleella. Askel ja osoittimien
paikka lasketaan uudelleen päävaiheesta 16 näytteen välein, joten osasävelet eivät ajelehdi toisistaan.

Osasävelen *k* paino on neljän tekijän tulo, joka lasketaan 48 näytteen välein ja liu'utetaan
näyte kerrallaan:

| Tekijä | Kaava | Mistä riippuu |
|---|---|---|
| Kielen voima | `k^-e` | `e` = eksponentti, ks. alla |
| Jousen paikka | `0,28 + 0,72·|sin(π·k·β)|` | `β` = 0,22 (tasto) … 0,055 (ponticello) |
| Runko | pohja + neljä resonanssia + nouseva kallistus | `body` |
| Yläpään vaimennus | `1 / (1 + (f / f_r)²)` | `f_r` = 5,5 kHz (tasto) … 9,5 kHz (ponticello) |

Painot normalisoidaan niin, että soittajan teho pysyy samana soinnin muuttuessa. Lähellä
Nyquist-taajuutta osasävelet häivytetään pois.

**Eksponentti** (pienempi = kirkkaampi, alaraja 0,45):

```
e = mix(1,08; 1,60; body)                         sello … viulu
  − mix(0,51; 0,85; body) · (velocity − 0,6)      soittovoimakkuus
  + 0,72 · (0,45 − position)                      tasto pyöristää, ponticello terävöittää
  + mix(0,30; 0,50; body) · (0,46 − paine)        paine terävöittää
```

Luvut on sovitettu vertailuäänitteisiin (ks. [mittaukset.md](mittaukset.md)). Sello on mezzofortessa
lähellä sahalaitaa (`e` ≈ 1), ja pp–ff muuttaa kaltevuutta sellossa noin 2,4 ja viulussa noin
4 dB/oktaavi.

**Runko.** Resonanssien keskitaajuudet ja leveydet liukuvat `body`-säätimellä sellon ja viulun välillä
geometrisesti, vahvistukset lineaarisesti. Puolivälissä on siis oma, alttoviulun suuntainen runkonsa
eikä kahden spektrin ristihäivytystä.

| | Resonanssit (Hz) | Vahvistukset | Pohja | Kallistus |
|---|---|---|---|---|
| Sello (`body` 0) | 195, 420, 760, 1750 | 0,95 / 0,25 / 3,6 / 3,6 | 0,40 | 2,4 yli 1500 Hz |
| Viulu (`body` 1) | 285, 520, 1030, 2650 | 0,15 / 0,90 / 0,50 / 3,5 | 0,12 | 4,0 yli 1000 Hz |

Kallistus on muotoa `f² / (f² + f_k²)`. Se kuvaa sitä, että runko säteilee matalimpia osasäveliä
heikosti. Taulukko ei ole minkään soittimen mittaus vaan sovite neljään tunnuslukuun, joten yksittäisen
resonanssin tarkkaan arvoon ei pidä nojata.

### Sellon lisäresonanssit

Lisäkerroksen määrä on `D = depth · (1 − body)`. Oletuksena D on nolla. Kun sävelen
taajuus on F, matalien kielten osuus L on D kertaa välille 0–1 rajattu `(290 − F) / 160`.
Edellä laskettuun eksponenttiin lisätään `0,31 · D + L · (0,36 − 0,41 · velocity)`.
Rungon painoihin lisätään ennen tehon normalisointia 131 ja 197 Hz:n korostukset, joiden
suhdetta `focus` säätää, sekä pienempiä korostuksia 390 ja 578 Hz:n ympärille.
Keskirekisterin ylempiä osasäveliä tasataan sävelkorkeuden mukaan, jotta vahvan resonanssin
ylitys ei aiheuttaisi äkillistä värinvaihdosta.

Osasävelet saavat taajuudesta riippuvan vaihesiirron. Sini- ja kosinipainojen pari
`((1−t²)/(1+t²), 2t/(1+t²))` säilyttää osasävelen tehon tavoitearvossa. Painot muuttuvat
48 näytteen aikana. Arvo t riippuu etäisyydestä 155, 410 ja 950 Hz:n alueisiin.
Stereosummassa on lisäksi kolme rinnakkaista kaistanpäästöä (131, 197 ja 390 Hz).
Niiden tila säilyy sävelvaihdossa. `reset` tyhjentää tilan. Kyseessä on sointivärikoe,
jonka taajuudet ovat kiinteitä. Soittimen ja huoneen osuuksia ei ole erotettu toisistaan.

**Rajoitus.** Osasäveliä on enintään 40. Matalimmilla nuoteilla ylin osasävel jää siksi mataliin
taajuuksiin (C2: 2,6 kHz, G2: 3,9 kHz), vaikka oikea sello soi niillä korkeammalle.

### Mitattu runko (`resonance`)

Uusi 0.5.0:ssa. Kun `resonance` on 0, mikään tässä kuvattu ei ole käytössä ja moottori toimii kuten 0.4.0.

**Miksi.** Yllä kuvatussa mallissa runko on vain osasävelten painoja, ja kaikki osasävelet lähtevät samassa
vaiheessa. Aaltomuoto on silloin suodatettu saha-aalto: yksi terävä pulssi jaksoa kohden. Oikeassa
soittimessa kopan resonanssit kääntävät osasävelten vaiheet eri asentoihin ja tekevät vierekkäisistä
osasävelistä eri vahvuisia, ja vibrato liikuttaa osasäveliä resonanssien yli. Tämän puuttuminen kuuluu
pörinänä ([mittaukset](mittaukset.md#mitattu-runko-050)).

**Toteutus.** Kaikkien äänten summa kulkee 135 rinnakkaisen kaistanpäästösuotimen läpi
(`Engine::Modal`, taulukko [`src/CelloBody.inc`](../src/CelloBody.inc)). Vasemmalla ja oikealla kanavalla
on oma tilansa, samat kertoimet ja eri lähtövahvistukset.

- *Taulukon alkuperä.* Iowan sellonäytteistä (2012-sarja, 94 ff-nuottia) mitattiin jokaisen osasävelen taso.
  Tasot jaettiin kahteen tekijään: nuottikohtainen lähde `taso − kaltevuus · log2(k)` ja kaikille yhteinen
  taajuusvaste. Jako vaatii yhden oletuksen: ff-nuottien keskikaltevuudeksi asetettiin 6 dB/oktaavi
  (saha-aalto). Tämä on valinta, ei mittaus. Mallin jäännöshajonta on 4,1 dB.
- *Alle 700 Hz:* 21 resonanssia, joiden taajuus, leveys, vahvistus ja etumerkki on sovitettu vasteeseen
  (virhe 1,0 dB tehollisarvona). Alle 150 Hz:n alue on vanhemmasta sarjasta, koska 2012-sarjassa siellä on
  liian vähän pisteitä. Sen tasoa nostettiin 6 dB; tämäkin on valinta.
- *700 Hz – 10,3 kHz:* 114 resonanssia 1,6–3,4 %:n välein, Q 32–60, satunnainen etumerkki ja taso.
  Yksittäiset resonanssit eivät vastaa oikeita, mutta viidesosaoktaavin verhokäyrä seuraa mittausta.
- *Oikea kanava:* samat resonanssit, yli 600 Hz:n vahvistuksilla eri etumerkit ja tasot. `width` säätää
  eron määrää (0 → neljäsosa, 1 → koko ero), joten soolokin on hieman stereo.
- *`body`:* koko taulukko siirtyy ylöspäin, viulussa kertoimella 2,75. Viulun runkoa ei ole mitattu erikseen.

**Lähde.** Kun runko on päällä, osasävelten painoissa ei ole runkoa eikä yläpään vaimennusta. Eksponentti
tulee samasta erottelusta:

```
e = clamp(1,46 − 0,51 · oktaavia noin 80 Hz:stä; 0,50; 1,50)   C-kieli jyrkin, A-kieli loivin
  + 0,39 · (1 − velocity)                                      pp noin 0,3 jyrkempi kuin ff
  + 0,72 · (0,45 − position) + 0,30 · (0,46 − paine)           kuten ennen
```

Kielikohtaiset kaltevuudet (C 8,8, G 7,0, D 5,2 ja A 3,2 dB/okt, ff) ovat 2012-sarjasta ja dynamiikan
vaikutus (mf +0,9, pp +1,9 dB/okt) vanhemmasta. Osasäveliä on enintään 80. Soittajan teho normalisoidaan
sen mukaan, mitä rungon kolmasosaoktaavivaste päästää läpi, joten nuottien tasot pysyvät lähellä toisiaan.

**Suhina.** Hartsikohina ja aaltoputki syötetään runkoon sellaisenaan (ei enää viiden kaistan suotimen läpi).
Lisäksi yli 1,5 kHz:n kohina summataan rungon ohi lähtöön kertoimella 3,0. Kerroin on sovitettu yhteen
konserttiäänitteeseen, jossa yli 3 kHz:n taso oli muuten 15–20 dB liian matala.

**Välitilat.** `resonance` ristihäivyttää painot, eksponentin ja lähdön vanhan ja uuden välillä. Väliarvot
ovat käyttökelpoisia mutta eivät vastaa mitään mitattua.

## 2. Aaltoputkikontakti

Kaksi viivelinjaa kuvaa kielen osia jousesta tallaan ja satulaan. Malli ajetaan kahdesti jokaista
näytettä kohden. Jousen ja kielen suhteellinen nopeus määrää pidon (`grip`): pito syntyy arvon
ylittäessä 0,66 ja irtoaa sen laskiessa alle 0,34. Irtoaminen on *luisto*, jonka `contactReleases()`
laskee.

**Soittajan käsi (uusi 0.3.0:ssa).** Jos kontakti ei ole luistanut kolmeen jaksoon, malli keventää
otetta (jumissa) tai lisää sitä (pelkkää liukua), kunnes kieli taas värähtelee. Ilman tätä raskas, hidas
jousi vaikeni kokonaan ylimmissä oktaaveissa. Korjaus palautuu 1,5 sekunnin aikavakiolla.

Aaltoputken aalto kulkee rungon suotimen läpi, ja sen määrä on `grain · (0,07 + 0,22 · wildness)`.
Sen vire pysyy mittauksissa noin ±10 sentin sisällä koko alueella. Malli on silti karkea ja normalisoitu, ei
SI-yksiköissä validoitu.

## 3. Hartsikohina ja kitkan purkaukset

Valkoinen kohina rajataan kaistalle, jonka alaraja on noin 94 Hz ja yläraja `position`-säätimestä
riippuen 2,6 kHz (tasto) … 9 kHz (ponticello). Kohinan tasoa ohjaavat

- `bite` = 0: lyhyt korostus jokaisella perussävelen jaksolla (alkuperäinen malli),
- `bite` = 1: aaltoputken luistot ja liu'un määrä (0.2.0:n kontaktimalli),
- soittovoimakkuus: kerroin `0,55 + 0,75 · velocity`,
- `grain`: määrä `grain · (0,045 + 0,14 · grain)`.

Kohina ja aaltoputken aalto summataan ja ajetaan **rungon suotimen** läpi: neljä kaistanpäästöä
samoilla keskitaajuuksilla ja vahvistuksilla kuin yllä, ylipäästö kallistukselle ja suora pohja.
Kitkaäänet saavat siis saman värin kuin sävel. Sellon runko päästää kohinakaistasta vähemmän läpi,
joten taso tasataan kertoimella 1,9 (sello) … 1,0 (viulu).

Mitattu vaikutus (`life` = `wildness` = 0, mf): harmonisten ulkopuolinen energia on `grain` 0,3:lla
noin 0,1 %, 0,65:llä 0,7 % ja 1,0:lla 3 %. Versiossa 0.2.0 `grain` 1,0 lisäsi sitä 0,01 prosenttiyksikköä.

## 4. Soittajan elämä

- **Jousenvaihdot.** Jokaisella soittajalla on oma jousen kierto, 2,0–5,9 s yhtä vetoa kohden
  (`speed`). Vaihdossa taso notkahtaa (`life`), ja `bowChange` lisää hidastumisen, paineen hellityksen
  ja uuden vedon tarttumisen.
- **Vibrato.** 3,9–5,7 Hz soittajasta riippuen, syvyys `vibrato · (5 + 19 · vibrato)` senttiä
  (enintään ±24), häipyy sisään verhokäyrän mukana.
- **Ajelehtiminen.** `life` liikuttaa virettä hitaasti enintään ±8 senttiä ja painetta ±0,12.
- **Luiston ajoitus.** `life` ja `wildness` heiluttavat luiston hetkeä. Tämä on soinnin karheuden
  päälähde, ja sen kohina kasvaa osasävelen järjestysnumeron mukana. Määrät ovat noin puolet 0.2.0:sta,
  koska yläsävelet ovat nyt paljon voimakkaampia.

## 5. Ensemble ja stereokuva

`ensemble` tuo soittajat mukaan yksi kerrallaan:

| `ensemble` | Soittajia | Kuva (`width` = 1) |
|---|---|---|
| 0 | 1 | keskellä |
| 0,5 | 2 täysillä, kolmas puolella | laidoilla ±0,92 |
| 1 | 4 | laidat ±0,92, sisäpari ±0,35 |

Tasot: `1`, `min(1, 2e)`, `clamp(2e − 0,5)`, `clamp(2e − 1)`. Summa normalisoidaan tehon mukaan.
Virepoikkeamat täydellä ensemblellä ovat noin −3, +5, −8 ja +10 senttiä, ja ne skaalautuvat
`ensemble`-arvolla. `width` kertoo panoroinnin: 0 antaa molempiin kanaviin saman signaalin.
Soittajaa, jonka taso on nolla, ei lasketa lainkaan.

## 6. Lähtöaste

- Äänen taso: `0,40 · gain · (0,16 + 0,84 · velocity)`. Yksi mf-nuotti on noin −25 dBFS RMS / kanava,
  viiden nuotin sointu noin −17 dBFS.
- DC-poisto 45 ms:n aikavakiolla.
- **Rajoitin.** Kynnyksen 0,70 alla lähtö on täsmälleen lineaarinen. Sen yli vahvistus seuraa huippua
  heti, pitää 50 ms ja palautuu 150 ms:n aikavakiolla, ja huippu jää alle 0,97:n. Ei ennakointia eikä
  viivettä. `limiterGain()` kertoo tämänhetkisen vahvistuksen (1 = ei rajoita).

## Parametrit

Kaikki paitsi `attack` ja `release` ovat välillä 0–1 ja tasoitetaan noin 35 ms:n aikavakiolla.

| Säädin | Oletus | Vaikutus |
|---|---:|---|
| `body` | 0,42 | 0 sello … 1 viulu: rungon resonanssit, kaltevuus ja velocityn herkkyys |
| `pressure` | 0,46 | Jousen paine: terävöittää sointia, lisää pitoa kontaktissa |
| `speed` | 0,48 | Jousen nopeus: vedon pituus, taso, kitkan artikulaatio |
| `position` | 0,45 | 0 sul tasto … 1 sul ponticello: jousen paikka, kirkkaus, kohinan kaista |
| `grain` | 0,30 | Hartsikohinan ja aaltoputken määrä |
| `wildness` | 0,14 | Luiston epäsäännöllisyys, yläsävelten värinä, aaltoputken osuus |
| `life` | 0,45 | Hidas ajelehtiminen, jousenvaihdon notkahdus, luiston heilunta |
| `vibrato` | 0,25 | Vibraton syvyys |
| `ensemble` | 0,50 | Soittajien määrä (1–4) ja virepoikkeamat |
| `width` | 0,72 | Stereoleveys |
| `attack` | 0,65 s | 0,015–12 s, S-muotoinen nousu |
| `release` | 1,4 s | 0,03–18 s |
| `gain` | 0,65 | Lähtötaso, lineaarinen kynnykseen asti |
| `bite` | 0 | Kitkakohinan ajoitus: jakson tahti → kontaktin luistot |
| `bowChange` | 0 | Jousenvaihdon hidastus, hellitys ja uusi tarttuminen |
| `depth` | 0 | Sellon lisäresonanssit, osasävelten vaihe ja kaltevuus |
| `focus` | 0,5 | Painotus 131 Hz:n suunnasta kohti 197 Hz:iä |
| `resonance` | 0 | Mitattu runko: 0 = vanha formanttimalli, 1 = 135 resonanssia, mitattu lähdespektri ja suora suhina |

`velocity` vaikuttaa kolmeen asiaan: tasoon, yläsävelten kaltevuuteen ja kohinan määrään.

## Rajapinta

```cpp
jousi::Engine engine;                    // noin 1,6 Mt, varaa kerran (esim. make_unique)
engine.setParameters(params);            // ennen prepare-kutsua arvot tulevat heti voimaan
engine.prepare(sampleRate);              // 32–96 kHz
engine.noteOn(60, 0.8f);                 // MIDI 28–96, velocity 0–1
engine.setPitchBend(2.0f);               // puolisävelaskelia, ±24, tasoitettu
engine.setSustain(true);                 // pedaali: noteOff odottaa, kunnes pedaali nousee
engine.process(left, right, frames);     // tai tick()
```

Kaikki kutsut samasta audiosäikeestä. `prepare`-kutsun jälkeen moottori ei varaa muistia, lukitse eikä
tee I/O:ta. Viivettä ei ole. Sama siemen ja samat kutsut tuottavat saman äänen lohkokoosta riippumatta.

### Sidonta

Kutsu `legato(43, 45, 0.7f)` ennen vanhan sävelen vapauttamista. Jos kutsu onnistuu,
vapauta aikanaan kohde `noteOff(45)`-kutsulla. Uutta `noteOn`-kutsua ei silloin tarvita.
Moottori valitsee viimeksi painetun lähdesävelen. Pelkällä pedaalilla soiva ääni ei kelpaa.
Virheellinen sävel, puuttuva lähde, ei-äärellinen tai nollaa pienempi tai yhtä suuri voimakkuus
palauttaa `false` muuttamatta tilaa. Positiivinen voimakkuus rajataan enintään yhteen.

Onnistunut vaihto säilyttää verhokäyrän, aaltoputken, jousen liikkeen ja vibraton vaiheen.
Uusi voimakkuus lähestyy tavoitetta 60 ms:n aikavakiolla. Taajuus siirtyy lineaarisesti
18 ms enintään neljän puolisävelaskeleen väleillä ja 5 ms suuremmilla hypyillä.
Sidonta vaatii kutsun soittavalta ohjelmalta. Automaattista sormituksen tunnistusta ei ole.
Samaan kohdesäveleen liittyvät äänet vapautuvat yhdessä kuten muulloinkin.

## Suorituskyky

Aiemmat versiot mitattiin yhdellä ytimellä (Xeon 2,3 GHz, GCC 13 `-O3`, 48 kHz), 12 ääntä:

| Asetus | Soittajia / ääni | 0.2.0 | 0.3.0 |
|---|---:|---:|---:|
| Rosin Close (`ensemble` 0,15) | 2 | 30,6 % | 14,0 % |
| Oletus (`ensemble` 0,50) | 3 | 30,7 % | 21,2 % |
| Warm Quartet (`ensemble` 0,93) | 4 | 30,5 % | 28,4 % |

Luvut koskevat versioita 0.2.0 ja 0.3.0. Uuden kerroksen kuormaa ei ole erikseen mitattu. Hitaat laskut (jousen kierto, vibrato, kertoimet) tehdään
16 näytteen välein, ja osasävelten silmukka vektoroituu. Suurin jäljellä oleva kuluerä on
aaltoputkikontakti.

**0.5.0.** Mitattu runko on yksi yhteinen vaihe, joten sen hinta ei riipu äänten määrästä: noin 1,4 % yhdestä
ytimestä (soolonuotti 1,3 → 2,7 %). Matalilla nuoteilla kuormaa lisää osasävelten määrä (enintään 80):
12 ääntä neljällä soittajalla vie 58 % ytimestä (Cello Section), vanhalla mallilla 42 % (Cello Choir).
Mitattu GCC 13:lla, `-O2`, sama kone, 10 s.

## Tunnetut rajat

- Presetit ovat lähtökohtia. Uusien selloasetusten luonnollisuutta ei ole vahvistettu kuuntelukokeella.
- Enintään 40 osasäveltä (ks. kohta 1).
- Ohjausväli on 16 näytettä näytteenottotaajuudesta riippumatta, eli 96 kHz:llä hitaat arvot päivittyvät
  tiheämmin kuin 48 kHz:llä. Ero on mitattu spektristä pieneksi, mutta ääni ei ole bitilleen sama.
- Ei MPE:tä, ei mod wheel- tai aftertouch-kytkentöjä (ne kuuluvat plugin-kuoreen).
- Ei kaikua, chorusta tai muuta tilaefektiä.
- Jousen nopeudesta mallinnetaan itseisarvo. Suunnan etumerkki ei vaihdu.
- **Mitattu runko on yhden sellon ja yhden mikrofonin vaste.** Vanhempi Iowan sarja antaa selvästi
  kirkkaamman vasteen. Yli 700 Hz:n resonanssit ovat tilastollisia. Huonetta ei mallinneta: kaiku kuuluu
  plugin-kuoreen.
- **`resonance` ja `depth` yhdessä** korostavat matalia resonansseja kahteen kertaan. Uudet presetit
  pitävät `depth`-arvon nollassa.

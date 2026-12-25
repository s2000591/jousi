# Jousi – kehityspäiväkirja

Uusin merkintä on ensin. Tässä eritellään koodin muutokset, mittaukset ja kuuntelutulkinnat. Versiosta 0.3.0 alkaen kuuntelunäytteet ovat kansiossa `samples/`; sitä vanhemmat olivat erillisessä kuuntelupaketissa.

## 26.12.2026 · 0.13.0 – soitettava Jousi

Painovoiman optimointi, kontrabasson ja alttoviulun taajuusvärit,
soittotavat, kuusi kokeilua sekä JUCE-standalone ja VST3. 21 uutta
kuunteluraitaa. Moottorin mittaus ja CTest läpäisty. Windows-laitteiston
kuuntelu ja 64 soittajan kuormitus jäävät jatkotyöksi.

## 25.12.2026 · 0.12.0 – orkesteri ja 9 × 6 -matriisi

Stemmajako, ryhmän ajoitus ja intonaatio sekä kuusi kokeellista
sointisäädintä. Yhteinen kielimalli mahdollistaa portaattoman siirtymisen
ryhmästä toiseen. Koekuuntelussa 19 versiota ja viisi Kakofonia-otosta. CTest 195/195 ja
measure_engine.py läpäisty. [Kuormitus](mittaukset.md#orkesteri).
Erilliset mitatut kontrabasson ja alttoviulun koppamallit ovat avoin jatkotyö.

## 25.12.2026 · 0.11.0 – soittajien ohjaamat X ja Y

Lisättiin jousikuorman ja virehajonnan kaksisuuntaiset syvyyssäädöt.
Kymmenen vertailua kahdella suotimella. GCC 14 Release, testiohjelma
suoraan ajettuna 182/182 ja measure_engine.py läpäisty.
[Ohjausten toiminta](moottori.md#modulaatiot).

## 25.12.2026 · 0.10.0 – Z-plane

Kaikki 30 mallia yhteiseen stereolähtöön, jotta kuorma ei kertautuisi
soittajaryhmien mukana. Renderöijä tukee mallinimeä, numeroa ja XY-liikettä.
CTest 178/178 ja measure_engine.py ajettu. [Kuormitus](mittaukset.md#z-plane)
osoittaa 64 soittajan aikarajaongelman. Koekuuntelussa neljä pitkää
sointua. Mallin vaihto vaatii uuden valmistelun.

## 25.12.2026 · 0.9.0 – Patina

Omistajan hyväksymä nauhasointi sai yhden säätimen. Kosketinkohtainen
aluke ja soittajakohtainen huojunta erottavat sen koko summan suodatuksesta.
CTest 146/146, measure_engine.py ajettu. Koekuunteluun tehtiin yhteensä
22 melodia- ja sointuraitaa, mukana Kirjaston seitsemän uutta XY-mallia.
[Vertailu](mittaukset.md#patina). Käyttöliittymä ja suotimien mahdollinen
integrointi instrumenttiin jäävät avoimiksi.

## 25.12.2026 · 0.8.0 – kuusi sointiväriä ja takarivit

Omistaja hyväksyi kaikki kuusi sointikokeilua ja kevyen takarivin.
Sointivärit toimivat soittajakohtaisesti ja takarivit yhteisessä stereosummassa.
Kuunteluun tehtiin 23 raitaa, joista 12 vertailee kuutta presetiä
melodialla ja soinnuilla. Katedraalin sointu kuulosti otteessa urkumaiselta,
Kuolleiden kuorossa sellon vokaaliväri erottui. Selainmikseri ristihäivyttää
yksittäisiä renderöintejä. Preseteissä kaikki ohjaimet vaikuttavat synteesissä.

CTest läpäisi 145 tarkistusta. Ajettiin myös measure_engine.py ja takarivikoe.
[Ajot ja tulokset](mittaukset.md#sointivärit-ja-takarivit). Auki ovat
yksittäisen yläsävelen erillinen jälkisointi ja takarivien monoyhteensopivuus
käyttäjän kuuntelussa.

## 25.12.2026 · 0.7.0 – lava ja vyöry

Omistaja pyysi kokeilua realismin ulkopuolella, soittajille omia paikkoja
ja kuormitusmittausta. Toteutin kiinteät sektorit ja niiden läpi kulkevan
jousiliikkeen erillisinä valintoina. Näin stereopaikkoja voi kuunnella
ilman liikettä. [Vertailut ja kuormitus](mittaukset.md#lava-ja-vyöry).
Suuren jousiston optimointi ja mittaus työaseman omassa isännässä ovat auki.

## 25.12.2026 · 0.6.0 – jousisto ja soittaja

Omistajan pyytämät massiiviset padit ja tulkitseva soittaja toteutettiin
Performance-luokassa. Ryhmien itsenäiset vedot tuovat vaihtelua pitkään
sointuun. Fraasin ajoitus säilyy, jotta saman nuottirivin voi vertailla.
Ensikuuntelussa tulkintaero jäi pieneksi. Toisessa kokeessa kvintti vaihtaa
vetoa ja suunta ohjaa kontaktia. [Toisto ja mittaukset](mittaukset.md#jousisto-ja-soittaja).
CTest läpäisi 126 tarkistusta. Suurimman kokoonpanon reaaliaikakuorma,
soittajan säätövara ja kuuntelupalaute ovat avoinna.

## 25.12.2026 · 0.5.0 – mitattu sellon runko

[Moottori](moottori.md#mitattu-runko-resonance) · [Mittaukset](mittaukset.md#mitattu-runko-050)

**Miksi.** Omistajan kuuntelupalaute 0.4.0:n Walton-parista: sello pörisee kuin saha-aalto, ja ero
alkuperäiseen kuuluu jo ensimmäisinä sekunteina. Mittaus vahvisti: verhokäyrä sykki perustaajuudella
kaistalla 0,8–3,2 kHz kolmesta viiteen kertaa syvemmin kuin äänitteessä. Syy oli rakenteessa, ei
säädöissä. Runko oli osasävelten painoja, jolloin kaikki osasävelet ovat samassa vaiheessa ja niiden
tasot muuttuvat tasaisesti. 0.4.0:n `depth` ja `focus` muuttivat spektriä mutta eivät tätä.

**Mitä tehtiin.**

1. Iowan sellonäytteistä (436 nuottia, kaksi sarjaa) erotettiin jousen lähdespektri ja kopan vaste.
2. Vasteeseen sovitettiin 135 resonanssia, joiden läpi kaikki ääni kulkee (`resonance`).
3. Lähteen kaltevuus riippuu nyt kielestä ja voimakkuudesta mittauksen mukaan, osasäveliä enintään 80.
4. Jousen suhina kuuluu myös rungon ohi.
5. Presetit Cello Solo ja Cello Section. `jousi_render --score` ja `--bend`. Näyte `jousi-soolo.mp3`.

**Kompromissit ja varaukset.**

- Vanha malli jäi rinnalle (`resonance` = 0), jotta aiemmat presetit eivät muutu. Kaksi runkomallia on
  ylläpitotaakka; jos uusi osoittautuu kuunneltuna paremmaksi, vanha kannattaa poistaa.
- Lähteen ja rungon erottelu nojaa oletukseen ff-nuottien 6 dB/oktaavin keskikaltevuudesta.
- Rungon tasapaino on 2012-sarjasta. Vanhempi sarja, johon 0.3.0 sovitettiin, on yli 1 kHz:n alueella
  noin 10 dB kirkkaampi. Sarjat eroavat soittimen tai mikrofonin paikan verran, eikä kumpikaan ole "oikea".
- Yli 700 Hz:n resonanssit ovat tilastollisia. Suhinan taso on sovitettu yhteen konserttiäänitteeseen.
- Konserttiäänitteen vertailussa kaiku lisättiin jälkikäteen. Kuivana moottori sykkii yhä enemmän kuin
  salissa äänitetty sello (0,49 vastaan 0,34), mutta suunnilleen saman verran kuin kaiuttomassa huoneessa
  äänitetty.
- Viulun suuntaan runko vain siirtyy ylöspäin. Viulua ei ole mitattu.
- Rungon mittaus- ja sovitusskriptit eivät ole vielä repossa, vain valmis taulukko.

**Tarkistukset.** 121/121 (Release, ASan ja UBSan). Vanhat presetit ja näytteet tavulleen ennallaan.
Windowsia ei ajettu paikallisesti; CI ajaa sen. Isäntäohjelmassa ei testattu.

**Kuuntelu.** Ei kuunneltu ennen julkaisua. Kysymykset:

1. Onko pörinä poissa Cello Solosta? Jos ei, missä rekisterissä se kuuluu?
2. Onko Cello Solo liian tumma tai ontto? `position` kirkastaa, `velocity` samoin.
3. Kuuluuko suhina luontevana jousen äänenä vai erillisenä kohinana?
4. Kuulostaako jokin yksittäinen nuotti selvästi muita kovemmalta tai ohuemmalta (resonanssin kohdalla)?

## 25.12.2026 · 0.4.0 – sidonta ja matalan sellon kaksi painotusta

**Miksi.** Aiemmassa erillisessä Laulava-kokeessa pitkä D tummui äkisti kesken fraasin.
Sävelen värimalli ylsi mittausvedon loppuvaimennukseen. Havainto koski jälkikäsittelyä.
Moottorissa erillinen haaste oli, että jokainen uusi `noteOn` käynnisti myös uuden alukkeen.

**Toteutus.** Uusi `legato` jatkaa samaa ääntä. Tavoitevoimakkuus muuttuu vähitellen.
Soolosellon kahdessa vertailuasetuksessa matalan C:n toinen tai kolmas osasävel
korostuu. Molemmissa on osasävelkohtainen vaihe ja lyhyt rungon jälkisointi.
Aiemmat yhdeksän asetusta ohittavat lisäkerroksen. Toteutus jatkaa 0.3.0:n pohjalta.

**Rajaus ja tarkistus.** Linuxin Release-testit ja ASan/UBSan läpäisivät 112 tarkistusta
vuototarkistuksen ollessa pois käytöstä. Perusmittauksen 54 nuottia säilyivät ennallaan.
Katso [mittaukset](mittaukset.md#soolosellon-vertailu). Uusien asetusten kuuntelu jää
arvioitavaksi. Tarkista erityisesti sävelvaihdot, suuren hypyn liuku ja matalan kielen paino.

**Kuuntelu.** Lisäsimme [kaksi vertailuparia](mittaukset.md#kuuntelunäytteet) kansioon `samples/`,
jotta sävelten sidontaa ja rungon painotusta voi arvioida samoilla otoilla myös ilman erillistä soitinta.
Chopin-parissa vaihtuu sellon asetus. Walton-parissa voi verrata alkuperäistä esitystä sen pohjalta
ohjattuun synteesiin. Poikkeuksena mukana oli 30 sekunnin ote alkuperäisäänitteestä (`Walton-A.mp3`).
Ote poistettiin samana päivänä omistajan päätöksellä; repossa on vain Jousen oma versio (`Walton-B.mp3`).
Moottori ei lue näitä tiedostoja. Muutos koskee vain kuuntelunäytteitä ja dokumentaatiota.

## 25.12.2026 · 0.3.0 – sointi vertailuäänitteiden mukaan, lineaarinen lähtö, neljä soittajaa

[Moottorin nykytila](moottori.md) · [Mittaukset ennen ja jälkeen](mittaukset.md) · [Avoimet asiat](tiekartta.md)

**Miksi.** Katselmuksessa moottori ajettiin ensimmäistä kertaa saman analyysin läpi kuin
vertailuäänitteet. Tulos: sointi oli paljon äänitteitä tummempi (osasävelet 8+ sellolla 1,5 %,
äänitteissä 13,8 %), velocity muutti käytännössä vain tasoa, lähdön kyllästys säröytti jo yhtä nuottia
(1,3 %, kahdellatoista 5,7 %), stereokuva oli lähes mono (L/R-korrelaatio 0,9) ja `grain` ei lisännyt
kohinaa mitattavasti.

**Mitä tehtiin.**

1. *Sointi.* Yläsävelten kaltevuus ja rungon resonanssit sovitettiin Iowan vanhempaan aineistoon
   (kolme dynamiikkaa). Velocitylla on nyt oma terminsä kaltevuudessa. Runko sai nousevan kallistuksen,
   ja `body` liu'uttaa resonansseja ristihäivytyksen sijaan.
2. *Kitkakerrokset.* Hartsikohina ja aaltoputken aalto kulkevat rungon suotimen läpi. Kohinan kaista
   aukeaa tallaa kohti, ja taso seuraa soittovoimakkuutta. `grain` on kalibroitu: 1,0 ≈ 3 % jäännöstä.
3. *Kontakti.* Aaltoputki vaikeni raskaalla, hitaalla jousella ylimmissä oktaaveissa. Nyt ote
   mukautuu, kunnes kieli taas luistaa.
4. *Lähtö.* Kyllästys korvattiin rajoittimella, joka on kynnyksen alla täsmälleen lineaarinen.
   Äänen taso nousi 7–8 dB.
5. *Ensemble.* Yhdestä neljään soittajaa per ääni. Soolo on keskellä, ja täysi ensemble levittyy
   laidasta laitaan.
6. *Suorituskyky.* Jokaisella osasävelellä on oma osoittimensa, ja hitaat laskut tehdään 16 näytteen
   välein. Yksi soittaja maksaa noin puolet entisestä.
7. *Rajapinta.* `setPitchBend`, `setSustain`, `limiterGain`.
8. *Työkalut.* `jousi_render`, `tools/measure_engine.py`, `tools/make_samples.py`, GitHub Actions
   (Linux ja Windows), kuuntelunäytteet kansiossa `samples/`.

**Kompromissit ja varaukset.**

- Viritys on tehty **mittauksilla, ei korvalla**. Kertoimet on sovitettu samaan aineistoon, jolla tulos
  mitataan, joten taulukot kertovat sovituksen onnistuneen, eivät sitä, miltä moottori kuulostaa.
  Kuuntelu on seuraava askel.
- Presetien arvot ovat ennallaan, mutta ne soivat eri tavalla: kirkkaammin, kovempaa ja leveämpänä.
  Vanhojen presetien bittitarkka yhteensopivuus 0.1.0:n ja 0.2.0:n kanssa päättyi tähän.
- Luiston heilunnan määrät (`life`, `wildness`) puolitettiin. Kirkkaammalla soinnilla sama heilunta olisi
  moninkertaistanut kohinan.
- `bite`-kitkan kerroin pieneni 0,6-kertaiseksi samasta syystä.
- Täysi ensemble (neljä soittajaa) vie lähes saman verran tehoa kuin 0.2.0:n kaksi.
- Rajoittimessa ei ole ennakointia. Äkillinen huippu saa vahvistuksen putoamaan yhden näytteen aikana.

**Katselmuksen virheet, jotka korjaantuivat työn aikana.**

- Väite "aaltoputki on C6:ssa 176 senttiä alavireinen" oli mittausvirhe. Vire pysyy noin ±10 sentin
  sisällä. Todellinen vika oli kontaktin vaikeneminen (kohta 3).
- Väite "kitkakerros on liian hiljainen" piti paikkansa `grain`-säätimen osalta, mutta ei suhteessa
  äänitteisiin: niissä harmonisten ulkopuolista energiaa on vielä vähemmän (0,1–0,3 %, mikrofoni
  1,5 m:n päässä). Moottorin jäännös tulee enimmäkseen luiston heilunnasta.

### Tarkistukset

- Linux, GCC 13.3, Release: 83/83. AddressSanitizer ja UndefinedBehaviorSanitizer: 83/83, ei löydöksiä.
- GitHub Actions: Ubuntu (GCC) ja Windows (MSVC), molemmat läpi.
- Ohjausvälin (16 näytettä) taajuudelta 3 kHz ja sen kerrannaisilta ei löytynyt erottuvaa ylimääräistä
  ääntä: taso oli enintään 5 dB viereisiä taajuuksia korkeampi (kolme nuottia, neljä asetusta, myös
  täysi vibrato ja `wildness` 1), mikä mahtuu kohinan hajontaan.
- Isäntäohjelmassa ei ole testattu. Plugin-käärettä ei ole.

### Kuuntelu

Näytteet ovat kansiossa [`samples/`](../samples) ja niiden sisältö [mittaukset.md](mittaukset.md):ssä.
Niitä ei ole kuunneltu ennen julkaisua. Kysymyksiä kuuntelijalle:

1. Onko mf–ff liian kirkas padiksi? Jos on, `velocity`-termin kerrointa pienennetään tai lisätään
   säädin dynamiikan määrälle.
2. Kuuluuko `grain` nyt hartsina vai erillisenä suhinana?
3. Onko Fraying Contact (jäännös 20 %) liikaa?
4. Onko täysi ensemble liian leveä tai liian epävireinen (±10 senttiä)?

## 25.12.2026 · 0.2.0 – jousen pito ja uusi veto

[Muutos ab1c3f0](https://github.com/s2000591/jousi/commit/ab1c3f004c1d530ddfa6fea244add6b380dda9ee) · [Kontaktimalli ja toistettavat mittaukset](contact.md)

**Miksi.** Lähietäisyydeltä kuultu jousi oli suunnittelun lähtökohta. Ensimmäisen version kitkarahina voimistui jokaisella perustaajuuden kierroksella, vaikka mallinnetun jousen pito ei sillä hetkellä muuttunut. Pitkässä äänessä tämä voi tehdä rouheudesta turhan säännöllistä. Samalla padin täytyy pysyä vireessä silloinkin, kun kontakti käyttäytyy epävakaasti.

**Ratkaisu.** Säilytimme harmonisen ytimen. Uusi `bite` siirtää kitkapurkausten ajoituksen asteittain aaltoputken pitotilan ohjaukseen. Eri kynnysarvot tarttumiselle ja irtoamiselle ehkäisevät toistuvaa laukeamista rajalla. `grain` säätää edelleen kitkakerroksen määrää. `bowChange` keventää painetta ja hidastaa jousen liikettä vedon lopussa. Paine palautuu viiveellä, joten uusi veto alkaa eri tavoin kuin vanha loppui.

**Kompromissi.** Nopeudesta mallinnetaan itseisarvo. Mekaanisen suunnan etumerkki ei vaihdu. Yhteys todelliseen paineeseen on vielä kokeellinen. Ennen laajempaa mallinnusta kannattaa selvittää, kuuluuko juuri suunnanvaihdon epäsymmetria vai ainoastaan äänenvoimakkuuden notkahdus.

**Sivukorjaus.** Kun kaikki 12 paikkaa ovat käytössä, keskeytetyn äänen viimeinen stereoarvo vaimennetaan lyhyesti. Näin vanhan soittajan viivepuskureita ei tarvitse pitää käynnissä. Testissä kaikkien äänten vaihdon suurin näytehyppy pieneni noin arvosta 0,154 arvoon 0,000060. Tämä tarkistaa näytearvon jatkuvuuden. Aallon kulmakerroin voi edelleen muuttua äkisti.

### Tarkistukset

- Linuxissa GCC 14.2, Release sekä AddressSanitizer ja UndefinedBehaviorSanitizer. Kaikki 62 tarkistusta läpäistiin. LeakSanitizer ei toiminut tässä ympäristössä. Windowsia ja isäntäohjelmaa ei testattu. Tämä versio on C++-moottori ilman plugin-käärettä.
- Seitsemän alkuperäisen presetin ensimmäisten 48 000 stereonäytteen tarkisteet täsmäsivät erillisissä 0.1.0- ja 0.2.0-ajoissa. Vertailu koskee tätä testiä. Äänten korvaus muuttuu myös vanhoissa asetuksissa.
- Fraying Hair -testissä kontaktin käyttö nosti peräkkäisten näytteiden erotuksen suhteellisen RMS-arvon 0,134:stä 0,163:een. Se osoittaa nopeiden muutosten lisääntymisen. Luonnollisuus arvioidaan erikseen.

### Kuuntelu 25.12.

Jokainen tiedosto sisältää yhden pitkän testiäänen. Näytetaajuus 48 kHz, siemen 123, voimakkuus 0,8, käsittely 240 näytteen lohkoissa. Taulukon asetukset annettiin ennen moottorin valmistelua. Jälkikäsittelynä kiinteä tasokorjaus arvoon −20 LUFS ja 0,5 sekunnin loppuhäivytys. 24-bittinen stereo-WAV.

| Tiedosto | Pohja | MIDI | Pito / koko kesto | bite | bowChange |
|---|---|---:|---|---:|---:|
| Jousi-Lahijousi.wav | Rosin Close → Rosin Contact | 55 | 14 / 16 s | 0,85 | 0,80 |
| Jousi-Hartsi.wav | Fraying Hair → Fraying Contact | 55 | 14 / 17 s | 0,85 | 0,80 |
| Jousi-Sellopadi.wav | Cello Choir | 48 | 18 / 23 s | 0,58 | 0,70 |
| Jousi-Tallan-vieressa.wav | Glass Bridge | 69 | 14 / 18 s | 0,91 | 0,65 |

Lyhyissä monokuunteluissa Hartsi toi rosoisuuden selvimmin pintaan. Sellopadissa pitkä, hitaasti muuttuva ääni toimi pehmeämmin. Lähijousen sävy pysyi melko tasaisena. Havainto on alustava. Tätä kierrosta ei kuunneltu sokkona eikä verrattu samassa tilassa soitettuun akustiseen soittimeen.

### Avoimet kokeet

1. Vertaa samalla voimakkuudella ja sävelkorkeudella uutta vetoa ja tasaista vetoa. Muuta ensin pelkkää `bowChange`-arvoa ja vasta sitten `bite`-arvoa. Tarkista erikseen hiljainen ja voimakas jousi.
2. Hanki vertailuaineisto, jossa mikrofoni on lähellä kontaktia ja jousen nopeus, paine ja paikka tunnetaan. Tutki, tarvitaanko malliin suunnan etumerkki tai hartsin hitaampi muisti. Toteutuspäätös on auki.

## 25.12.2026 · 0.1.0 – viiteaineisto ja ensimmäinen moottori

[Ensimmäinen toteutus](engine-design.md) · [Analyysi](reference-analysis.md) · [Lähteet](reference_manifest.csv) · [Mittaukset](reference_metrics.csv)

Tavoitteena oli sekä viulun että sellon suuntaan muuntuva padisointi. Iowan vanhemmassa aineistossa voimakkaampi soitto kasvatti ylimpien osasävelten osuutta molemmilla soittimilla. Siksi soittovoimakkuus vaikuttaa myös yläsävelten painotukseen. Eri äänityssessioiden ero oli suuri, joten niiden keskiarvoa ei otettu yleiseksi tavoitesoinniksi.

Riippumattomassa uusinta-ajossa ladattiin kaikki 31 AIFF-tiedostoa lähdeluettelon osoitteista. Jokaisen tarkistussumma täsmäsi. Analyysin 109 riviä vastasivat tallennettua CSV:tä kaikissa sarakkeissa, kun järjestys oli tiedostonimen mukainen. Alkuperäiset 50 moottoritarkistusta läpäistiin. Mittausten toistettavuus ei vielä osoita, että mallin jousikontakti vastaisi lähimikitystä.

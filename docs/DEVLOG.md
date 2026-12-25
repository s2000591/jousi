# Jousi – kehityspäiväkirja

Uusin merkintä on ensin. Äänitiedostot ovat erillisessä kuuntelupaketissa. Tässä eritellään koodin muutokset, mittaukset ja kuuntelutulkinnat.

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

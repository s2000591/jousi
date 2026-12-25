# Jousi – akustinen vertailuaineisto, kierros 1

## Lähde ja rajaus

University of Iowa Electronic Music Studios, Lawrence Fritts: [Musical Instrument Samples](https://theremin.music.uiowa.edu/MIS.html). Julkaisija sallii näiden yksittäisten soitinääninäytteiden lataamisen ja käytön projekteissa ilman rajoituksia. Näytteet ovat vain ulkoinen mittausaineisto.

- [Viulu 2012](https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISViolin2012.html) ja [sello 2012](https://theremin.music.uiowa.edu/MIS-Pitches-2012/MISCello2012.html): 19 yksittäistä arco ff -näytettä, 24-bit / 44,1 kHz stereo. Kaiuton huone, mikrofoni noin 1,5 m soittajasta. Sivukohtaiset tiedot ovat tarkemmat kuin MIS-etusivun yleinen kuvaus 24/96-äänityksistä.
- [Viulu (vanhempi)](https://theremin.music.uiowa.edu/MISviolin.html) ja [sello (vanhempi)](https://theremin.music.uiowa.edu/MIScello.html): 12 tiedostoa, joissa on yksittäisiä puoliaskelittain soitettuja nuotteja erillään; pp, mf, ff, G- ja D-kieli. Näistä poimittiin 90 aktiivista jaksoa analyysiin. Äänitysten järjestely ja säätö eivät ole suoraan vertailukelpoisia vuoden 2012 aineiston kanssa.

Yhteensä 31 AIFF-tiedostoa, 109 analysoitua nuottijaksoa (55 selloa ja 54 viulua), noin 91 MiB ääntä paikallisesti. Raakaääniä ei commitoida; erillinen hakuskripti mahdollistaa toiston.
Tiedostokohtaiset URL:t ja SHA-256-tarkistussummat: reference_manifest.csv. Tarkka numeerinen tulos: reference_metrics.csv.

## Menetelmä

- FFmpeg/ffprobe dekoodaa alkuperäiseen näytteenottotaajuuteen, ensimmäinen kanava (ei stereosummaa). Ei nuottikohtaista normalisointia.
- Vanhemmat tiedostot segmentoidaan 20 ms RMS-ikkunoilla ja suljetaan lyhyitä hiljaisia aukkoja; sävelkorkeus päätellään segmentin autokorrelaatiosta tiedostonimen ilmoittamalla alueella. Havaittiin toistoja ja poikkeamia, joten yksittäisten chroma-tunnisteiden sijaan käytetään leveitä ryhmätilastoja.
- Havaitaan aktiiviset ikkunat (18 % tiedoston maksimi-ikkuna-RMS:stä), käytetään niiden keskimmäistä puolikasta sustain-vertailuun. 85 ms Hann-ikkuna, 25 ms hop, zero-padding. Nuotin ympärillä ±95 sentin harmoninen summapistemäärä.
- Harmoniset energiakentät yhdistetään f0:n monikertojen ympärillä. Lasketaan spektrin painopiste, ensimmäisen kolmen ja vähintään kahdeksannen harmonisen energiaosuudet, ensimmäisten 16 harmonisen energiakaltevuus (dB/oktaavi yläsävelnumerossa) sekä harmonisten ikkunoiden ulkopuolinen energia.
- Sävelkorkeuden P10–P90-vaihteluväli, ei vibraton suora estimaatti. Globaali RMS suhteessa digitaaliseen maksimiin. Alukea arvioidaan suhteessa sustain-mediapintaan, ei absoluuttisesti soittajan jousen kosketukseen.
- Ei lähimikrofonin tai jousipaineen mittausta, ei täydellistä harmoninen/kohina-erottelua. Erityisesti matalilla sävelillä harmoniset maskit ovat leveitä ja voivat sisällyttää kohinaa. Kapeilla harmonisilla maskeilla vibrato voi puolestaan näkyä jäännösenergiana. Kohina-arviota ei tulkita erilliseksi jousikitkan RMS:ksi.

## Havainnot

Vanhempi aineisto (15 jaksoa / soitin / dynamiikka); mediaanit. RMS dBFS, painopiste Hz, slope dB/oct, H1–3 / H8+ % harmonisesta energiasta, residual % tarkastellusta kokonaisenergiasta:

| Soitin | Dyn. | RMS | Painopiste | Slope | H1–3 | H8+ | Residual |
|---|---|---:|---:|---:|---:|---:|---:|
| Sello | pp | -33.82 | 499 | -6.81 | 70.71 | 8.02 | 0.14 |
| Sello | mf | -23.28 | 611 | -5.26 | 58.56 | 13.80 | 0.07 |
| Sello | ff | -18.74 | 857 | -4.15 | 40.39 | 25.62 | 0.14 |
| Viulu | pp | -41.69 | 716 | -10.94 | 90.30 | 1.52 | 0.29 |
| Viulu | mf | -33.28 | 951 | -7.38 | 74.70 | 5.00 | 0.12 |
| Viulu | ff | -29.90 | 1338 | -5.68 | 58.53 | 11.91 | 0.17 |

Vuoden 2012 ff-näytteissä harmoninen slope -9.00 dB/oct (sello) ja -9.15 (viulu); ensimmäisten kolmen osuus 81.85 % ja 75.84 %. Mediaanipainopisteet noin 417 Hz ja 1591 Hz. Yksittäiset äänet poikkeavat selvästi toisistaan. Eri sessioita ei pitäisi sovittaa yhdeksi universaaliksi tavoitekäyräksi: soittimen, mikrofonin, nuottialueen ja soittotavan vaikutukset sekoittuvat.

- Dynamiikka vaikuttaa spektriin, ei vain äänenvoimakkuuteen. Vanhemman viuluaineiston H8+ mediaani kasvaa 1.52 → 11.91 %, sellon 8.02 → 25.62 %.
- Viulussa muutos pp–ff on kaltevuudessa voimakkaampi kuin sellossa. Tästä seurasi moottorin soittovoimakkuuteen ja jousen paineeseen kytketty yläsävelten kaltevuus, runkomorfin mukaan muuttuvalla herkkyydellä. Se on suuntaa antava kalibrointi, ei tilastollinen optimointi.
- Sustainin harmonisten maskien ulkopuolelle jää tässä aineistossa melko vähän energiaa. Tätä ei pidä yleistää lähelle jouseen sijoitettuun mikrofoniin. Siksi rouheus on käyttäjän hallittava, epälineaarisen kontaktin kanssa kytkeytyvä tekstuurikerros, ei aina vahva kohina.
- Sävelkorkeuden P10–P90-mediaanit vanhassa aineistossa 2–6 senttiä; kaksi jaksoa ylittää nimellisen sävelen 50 sentin poikkeaman. Algoritmi, tiedostonimet ja äänityksen intonaatio voivat kaikki vaikuttaa. Ei perustus sille, että kaikki oikeat viulistit käyttävät samanlaista vibratoa.
- Osa aiotusta lähiäänen erotuksesta jää mittaamatta (jousikarvat, hartsin mikrorahina, suora jousenvaihdos). Tarvitaan myöhemmin hallittuja lähimikitettyjä ottoja, joissa paine, sijainti ja nopeus muuttuvat erikseen.

## Toistaminen

```sh
python tools/fetch_references.py
python tools/analyze_references.py references docs/reference_metrics.csv
```

Python-skripti tarvitsee numpy ja scipy sekä ffmpeg/ffprobe. Haku käyttää standardikirjastoa. Ei audioexporttia, vain yhteenvetomittaukset.

## Jatkolähteet (ei ladattu tällä kierroksella)

- [Good-Sounds](https://www.upf.edu/web/mtg/good-sounds): bow velocity / bridge position -metadata, hyviä ja tarkoituksellisesti huonoja ääniä. Alkuperäinen CC BY-NC 4.0; uudempaan CC BY -julkaisuun on viite [DOI](https://doi.org/10.34810/data2314), tarkista varsinainen sisältö ja lisenssi. Ei tässä vaiheessa käytetty.
- [The Bowed String / IWK](https://iwk.mdw.ac.at/the-bowed-string/): mitatut kielivoimat ja robotin jousiparametrit, [Zenodo data](https://zenodo.org/records/17749111). Hyödyllinen seuraavassa fysikaalisen bow-contact-kerroksen kalibroinnissa; tässä ensimmäinen normalisoitujen arvojen kokeilumalli.
- [UNSW: articulation and vibrato](https://phys.unsw.edu.au/jw/violinarticulation.html): tasto/ponticello-spektri ja rungon vaikutus vibraton sointiin. Käytetty suunnittelun laadullisena taustana, ei ladattuja näytteitä.


## Alttoviulu ja kontrabasso 26.12.2026

[Iowan yliopiston MIS](https://theremin.music.uiowa.edu/MIS.html).
Aja projektin juuresta `python tools/section_samples.py` ja
`python tools/section_analysis.py`. 32 erillistä ff-ääntä, kahdeksan
jokaista soitin- ja soittotapayhdistelmää kohti. Arco-ottojen
oktaavikaistojen mediaanit suhteessa kunkin oton voimakkaimpaan kaistaan.

| Soitin | 60 Hz | 120 Hz | 240 Hz | 480 Hz | 960 Hz | 1920 Hz | 3840 Hz |
|---|---:|---:|---:|---:|---:|---:|---:|
| Alttoviulu | −62,6 | −56,2 | −1,5 | −0,7 | −6,8 | −8,2 | −20,5 |
| Kontrabasso | −6,6 | 0 | −12,5 | −13,3 | −22,0 | −33,0 | −47,1 |

Pizzicaton viimeinen −20 dB ylitys oli alukkeesta laskettuna 0,12 ja
0,50 s. Mittaus sisältää sävelkorkeuden, jousen ja tilan vaikutuksen.
Näiden perusteella sovitettiin väljät spektripainot ja näppäilyn vaippa.
Erillistä kopan impulssivastetta ei mitattu.
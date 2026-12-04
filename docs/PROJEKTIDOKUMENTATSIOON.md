# Arduino Mängulaud

**Õppeaine:** IFI6203.DT Robootika  
**Autorid:** Marcus Puust, Jan Aaron Einloo  
**Semester:** 2026 sügis  
**Dokumentatsiooni alus:** Arduino Mängulaud v1.2 (Simon Says v1, Reaction Solo v2 ja Reaction Multiplayer v1) ning meeskonna Notioni riistvara- ja kokkupanekumaterjalid.

> **Staatus:** mängurežiimide loogikat on kontrollitud Wokwi simulaatoris. Füüsilisi komponente on eraldi katsetatud, kuid kogu mängulaua toimimist v1.2 programmiga ei ole dokumentatsiooni koostamise hetkeks lõplikult kinnitatud. Skeemid kirjeldavad kavandatud ja osaliselt kokkupandud lahendust; kontrollimist vajavad punktid on allpool eraldi märgitud.

## Projekti eesmärk ja loodava seadme lühikirjeldus

Arduino Mängulaud on 3D-prinditud korpuses interaktiivne elektrooniline mängulaud, mille neljas nurgas on sisseehitatud LED-valgustusega arcade-nupud. Seadet juhib Arduino Uno R3. Mängurežiime, raskusastmeid ja muid valikuid juhitakse KY-040 pöördkooderiga; 20×4 I²C LCD-ekraan näitab menüüd ning mängu tulemusi. KY-006 piesomoodul annab retro-arcade'i stiilis helilist tagasisidet.

Mängulaual on **kaks mängutüüpi ja kokku kolm mängurežiimi**:

1. **Simon Says (mälumäng):** Arduino esitab eri värvi nuppude ja helide abil järjestuse. Mängija kordab selle samas järjekorras. Igas järgmises voorus lisatakse üks värv; vea või ajalimiidi ületamise korral mäng lõpeb. Kolm raskusastet muudavad näitamise kiirust ja vastamise ajapiiri.
2. **Reaction Solo (ühe mängija reaktsioonitest):** juhusliku ooteaja järel süttib üks neljast nupust. Mängija peab vajutama just seda nuppu. Üks mäng koosneb **viiest õnnestunud katsest**, mille järel kuvatakse parim ja keskmine reaktsiooniaeg. Vale vajutuse või valestardi järel sama katse kordub.
3. **Reaction Multiplayer (mitme mängija reaktsioonivõistlus):** korraga osaleb 2–4 mängijat. Pärast juhuslikku ooteaega süttivad kõigi osalejate nupud; kiireim korrektne vajutaja võidab vooru. Programm tuvastab valestardi ja sama mõõdetud ajaga vajutuste korral viigi.

Projekti eesmärk on rakendada sisendite töötlemist, mängu olekute haldamist, ajastust, juhuslike jadade genereerimist ning elektriliste väljundite juhtimist ühes seadmes. Mängurežiimid kasutavad sama riistvara, kuid erinevat otsustusloogikat. Seade sobib nii mängimiseks kui ka õppeprojekti tehniliste lahenduste demonstreerimiseks.

## Sisendite loetelu

| Sisend | Mida süsteem tuvastab | Komponent ja töötlemine |
|---|---|---|
| Arcade-nupp 1 (kollane) | Nupu vajutus ja selle algushetk | D2, `INPUT_PULLUP`; NO/COM lülitikontaktid |
| Arcade-nupp 2 (roheline) | Sama | D3, `INPUT_PULLUP` |
| Arcade-nupp 3 (sinine) | Sama | D4, `INPUT_PULLUP` |
| Arcade-nupp 4 (punane) | Sama | D5, `INPUT_PULLUP` |
| KY-040 pööramine | Pööramise suund ja menüüvaliku muutus | CLK D12, DT D11 |
| KY-040 vajutus | Lühike ja vähemalt 2 s pikk vajutus | SW A1, `INPUT_PULLUP` |

Nuppude kontaktipõrget filtreeritakse tarkvaraliselt **25 ms**. Reaktsiooniaeg arvutatakse Arduino `millis()` ajatempli abil; `millis()` on sisemine ajastusfunktsioon, mitte eraldi füüsiline andur. Koodis kasutatakse juhuslikkuse algväärtuse seadmiseks vaba analoogsisendi A0 lugemit.

## Väljundite loetelu

| Väljund | Milleks kasutatakse | Ühendus |
|---|---|---|
| Neli arcade-nupu 12 V LED-i | Simon Says'i jada esitamine, nupuvajutuse tagasiside, reaktsioonimängu stardisignaal, võitja/vea tähistamine | Arduino D6–D9 juhivad eraldi N-kanaliga MOSFET-ide väravaid; LED-id saavad toite 12 V ahelast |
| KY-006 passiivne piesomoodul | Iga nupu iseloomulik heli, menüühelid, stardi-, vea-, võidu- ja rekordiefektid | Juhtsignaal D10; mooduli tegelik viigustus vajab kinnitamist |
| LCD 20×4 (PCF8574 I²C-mooduliga) | Menüü, mängu tüüp ja raskusaste, tase, reageerimisaeg ning tulemused | SDA A4, SCL A5; 5 V ja GND; koodis esialgne aadress `0x27` |

v1.2 kood on kohandatud 20×4 LCD jaoks, kuid olemasolevad menüü- ja tulemusteated kasutavad peamiselt **kahte esimest rida**. Alumiste ridade kasutamine on võimalik hilisem täiendus.

## Nõuded loodavale seadmele

### Üldised nõuded

- Arduino käivitamisel ilmub LCD-le peamenüü, kus saab valida **Simon Says** või **Reaction Game**.
- Reaction Game'i alammenüüs saab valida **Solo (5 katset)** või **Multiplayer**.
- Multiplayeri valimisel saab määrata osalejate arvu **2–4**.
- Enne mängu alustamist saab valida raskusastme **Lihtne / Keskmine / Raske**.
- KY-040 keeramine muudab menüüvalikut; **lühike vajutus** kinnitab valiku ja **pikk vajutus (2 s)** viib menüüs tagasi. Mängu ajal pikk vajutus taaskäivitab mängu; lõpptulemuse ekraanil lühike vajutus alustab uuesti ja pikk viib peamenüüsse.
- Iga režiim kasutab samu nelja nuppu ja LED-väljundit. Kood väldib nuppude kontaktipõrkest tulenevaid topeltvajutusi.
- Menüüde ja mängude jaoks on eristatavad mitteblokeerivad retrostiilis heliefektid.
- Iga mängu viimati valitud raskusaste säilib programmi töö vältel eraldi. See ei tähenda püsivat salvestamist pärast toite eemaldamist.

### Simon Says (v1)

- Vooru algul näidatakse olemasolevat jada järjestikku: iga samm koosneb LED-ist ja vastavast toonist.
- Iga eduka vooru järel lisatakse juhuslikult üks samm; maksimaalne jada pikkus koodis on **32 sammu**.
- Kasutaja peab vajutama sama järjestuse nuppe.
- **Lihtne:** järgmise vajutuse ajalimiit 7 s; **Keskmine:** 5 s; **Raske:** 3 s. Ajalimiit kehtib **iga järgmise vajutuse** kohta eraldi.
- Raskusaste ning läbitud tasemed mõjutavad jada esitamise kiirust.
- Vale nupu või ajalimiidi ületamise korral mäng lõpeb, kõlab kaotusheli, kõik LED-id vilguvad ning LCD kuvab põhjuse ja **edukalt läbitud voorude** arvu.

### Reaction Solo (v2)

- Üks mäng koosneb viiest **õnnestunud** katsest.
- Iga katse alguses peavad mängunupud olema vabastatud. Seejärel valib Arduino juhuslikult ühe neljast nupust ja uue juhusliku ooteaja.
- Stardisignaalina süttib vastav LED ja kõlab heli. Reaktsiooniaega mõõdetakse millisekundites stardisignaalist kuni tuvastatud vajutuseni.
- Õige nupuvajutus salvestab katse aja; LCD näitab tulemust umbes **2 sekundit**, seejärel algab järgmine katse automaatselt.
- Vale nupu või valestardi korral kuvatakse veateade ning sama katse number kordub; viga ei lähe viie õnnestunud aja keskmisse.
- Viie eduka katse järel kuvatakse **mängu parim ja keskmine aeg**. Lisaks hoitakse töö ajal meeles üle mängude senine parim reaktsiooniaeg.

### Reaction Multiplayer (v1)

- Kasutaja valib 2, 3 või 4 osalejat. Osalejad kasutavad vastavalt esimesi kahte, kolme või nelja mängunuppu.
- Juhusliku ooteaja järel süttivad osalevate mängijate LED-id ja kõlab stardiheli.
- Esimene korrektne vajutus määrab vooru võitja ja reaktsiooniaja. Kui mitu vajutust saavad sama mõõdetud ajatempli, kuvatakse viik.
- Enneaegne vajutus katkestab vooru ja kuvatakse valestardi teade.
- Vooru tulemuse järel saab alustada uut vooru või naasta peamenüüsse.
- **Mitme vooru punktitabelit ei ole v1-s**; tulemus määratakse ühe vooru kaupa.

### Raskusastmed

| Raskusaste | Simon Says: aeg ühe järgmise vajutuse jaoks | Reaktsioonimängud: juhusliku ooteaja vahemik |
|---|---:|---:|
| Lihtne | 7 s | ligikaudu 3–5 s |
| Keskmine | 5 s | ligikaudu 2–4 s |
| Raske | 3 s | ligikaudu 1–4 s |

Reaktsioonimängude raskusaste muudab ooteaja vahemikku; see ei muuda reaktsiooniaja mõõtmise põhimõtet. Konkreetse katse ooteaeg genereeritakse iga kord uuesti.

## Süsteemi füüsiliste komponentide loetelu

Üksikasjalik komponentide, koguste, ühendusmaterjalide ja mehaaniliste detailide loetelu on failis [komponentide-loetelu.md](../hardware/komponentide-loetelu.md). Põhikomponendid on järgmised:

| Komponent | Kogus | Valiku põhjendus |
|---|---:|---|
| Arduino Uno R3 | 1 | Kursuse platvorm; piisavalt sisendeid, väljundeid ja teegitugi |
| 12 V LED-iga arcade-nupp (kollane, roheline, sinine, punane) | 4 | Suured füüsilised sisendid ja igale mängijale eraldi valgussignaal |
| LCD 20×4 I²C-mooduliga | 1 | Menüüde ja mängutulemuste kuvamine; kaks I²C signaalijuhet |
| KY-040 pöördkooder | 1 | Menüüdes liikumine ja valikute kinnitamine ühes moodulis |
| KY-006 passiivne piesomoodul | 1 | Programmeeritavad mänguhelid ja retro-arcade'i helijadad |
| 2N7000 või BS170 N-kanaliga MOSFET | 4 (+1 varu) | 12 V LED-ide lülitamine 5 V juhtsignaaliga |
| 120 Ω värava jadatakisti ja 10 kΩ allatõmbetakisti | Kumbagi 4 | MOSFET-i väravaahela juhtimine ning kindel väljalülitatud olek |
| 12 V / 1 A alalisvooluadapter (+ keskel) | 1 | Kavandatud toiteallikas |
| Breadboard ja ühendusjuhtmed | 1 komplekt | Komponentide ühendamine ja katsetamine |
| 3D-prinditud korpus ja kaas | 1 komplekt | Nelja nupu ja elektroonika paigutus umbes 210 × 230 mm korpuses |

**Kinnitamisele kuuluvad detailid:** MOSFET-ide täpne mudel ja viigustus, KY-006 mooduli tegelikud kontaktid, arcade-nuppude LED-ide 12 V voolupiiramine ja voolutarve, toiteahela mõõdetud pinged ning lõplikud juhtmepikkused. 120 Ω ja 10 kΩ MOSFET-takistid ei asenda LED-i enda voolupiiramist.

## Süsteemi füüsiliste komponentide ühendusskeem

### Skeemid

![Mängulaua elektriline ühendusskeem](../hardware/wiring-diagram.png)

![Breadboard'i ühenduste paigutus](../hardware/breadboard-paigutus.png)

![Komponentide paigutus korpuses](../hardware/korpuse-paigutus.png)

Täpsem juhend: [kokkupaneku-juhend.md](../hardware/kokkupaneku-juhend.md).

### Arduino viigijaotus

| Funktsioon | Arduino viik | Märkus |
|---|---|---|
| Nupud 1–4 | D2, D3, D4, D5 | NO → sisend; COM → ühine GND; `INPUT_PULLUP` |
| LED-ide juhtimine 1–4 | D6, D7, D8, D9 | Iga väljund juhib MOSFET-i väravat läbi 120 Ω takisti |
| Piesomooduli juhtsignaal | D10 | Mooduli tegelik viigustus vajab kinnitamist |
| KY-040 CLK / DT / SW | D12 / D11 / A1 | SW kasutab `INPUT_PULLUP`-i |
| LCD I²C SDA / SCL | A4 / A5 | LCD toide 5 V ja GND, esialgne aadress `0x27` |

Kavandatud LED-juhtimisahelas ühendub MOSFET-i **Source** GND-ga, **Drain** arcade-nupu LED− kontaktiga ning nupu **LED+** sobiva 12 V toiteahelaga. Iga värava ja GND vahel on 10 kΩ takisti. MOSFET-i tegelikud jalad tuleb tuvastada kasutatava mudeli andmelehe järgi.

Kavandatud toitelahenduses jõuab 12 V adapter Arduino DC-pessa ja LED-ide toiteahel kasutab Arduino VIN-i kaudu saadaolevat sisendpinget. **VIN ei ole stabiliseeritud 12 V väljund**; USB kaudu toites ei ole VIN-il 12 V garanteeritud. Enne pingestamist tuleb kontrollida polaarsust, 5 V ja 12 V rööbaste eraldatust ning tegelikke toitepingeid. Kõik juhtimisahelad kasutavad ühist GND-d.

## Süsteemi juhtiv pseudokood koos kommentaaridega

```text
KÄIVITAMINE:
    Määra nupud sisenditeks ja LED-ide juhtviigud väljunditeks
    Käivita LCD ja piesomooduli helijuhtimine
    Algväärtusta pöördkooder ja kontaktipõrke filtreerimine
    Kuva mängude peamenüü

PEATSÜKKEL (kordub pidevalt):
    Loe kõigi mängunuppude olekud
    Filtreeri kontaktipõrge (25 ms) ja tuvasta uued vajutused
    Loe pöördkooderi pööramine ning lühike/pikk vajutus
    Uuenda mitteblokeerivat heli ajastust

    KUI olek on menüü:
        Keeramisega muuda mängu, mängijate arvu või raskusastet
        Lühikese vajutusega kinnita valik või alusta mängu
        Pika vajutusega liigu eelmisse menüüsse

    KUI olek on SIMON_SAYS:
        Vooru alguses lisa jadale üks juhuslik värv
        Esita kogu jada LED-ide ja helidega
        Oota kasutajalt nupuvajutusi
        Kui järgmine vajutus on õige ja õigeaegne:
            Liigu jadas järgmise sammu juurde
            Kui kogu jada sai õigesti korratud, alusta uut vooru
        Muidu:
            Esita kaotusheli, vilguta LED-e ja näita tulemust

    KUI olek on REACTION_SOLO:
        Oota kõigi nuppude vabastamist
        Vali juhuslik nupp ja juhuslik ooteaeg
        Kui nuppu vajutatakse enne signaali, korda katset
        Süüta valitud LED ja fikseeri stardiaeg
        Kui vajutati valet nuppu, korda katset
        Kui vajutati õiget nuppu:
            Arvuta reaktsiooniaeg ja salvesta tulemus
            Kuva katse tulemus
            Kui õnnestunud katseid on vähem kui viis:
                Alusta automaatselt järgmist katset
            Muidu:
                Kuva viie aja parim ja keskmine tulemus

    KUI olek on REACTION_MULTIPLAYER:
        Oota mängijate nuppude vabastamist
        Oota juhuslik aeg; enneaegne vajutus on valestart
        Süüta kõigi osalejate LED-id ja fikseeri stardiaeg
        Leia esimesena tuvastatud korrektne vajutus
        Kui vajutustel on sama ajatempli väärtus, kuva viik
        Muidu kuva võitja ja tema reaktsiooniaeg

    Mängu lõppedes:
        Lühike pöördkooderi vajutus = sama mäng uuesti
        Pikk pöördkooderi vajutus = tagasi peamenüüsse
```

Tarkvaras kasutatakse **olekumasinat**: korraga on aktiivne üks menüü või mängufaas. Ajastamisel kasutatakse peamiselt `millis()`-t, et heli, nupud ja mänguloogika ei vajaks pikki blokeerivaid `delay()`-käske. Heliefektid esitatakse järjestatud toonidena `tone()` abil.

## Testimine ja edasised kontrollid

**Simulaatoris kontrollitud:** Simon Says v1, Reaction Solo v2 ja Reaction Multiplayer v1 eraldi; ühise programmi menüü ja mängurežiimid on Wokwis testitud varasema kasutajatagasiside järgi. Uuendatud füüsilise riistvara seadetega **v1.2** ei ole siin dokumentatsioonis märgitud lõplikult füüsiliselt valideerituks.

**Füüsilise prototüübi testimisel kontrollida:** LCD kuvamine ja I²C aadress, KY-040 suund ja vajutused, neli nupusisendit, MOSFET-ide ja LED-ide töö, KY-006 ühendus ja retrohelid, kõik kolm mängurežiimi, reaktsioonimängude ajamõõtmine ning toitepinged.

**Enne lõpliku esituse kinnitamist:**

- [ ] Kinnitada MOSFET-ide mudel ja Drain/Gate/Source viigustus.
- [ ] Kinnitada KY-006 mooduli tegelik signaali-, toite- ja maakontakt.
- [ ] Kontrollida 12 V arcade-nuppude LED-moodulite vajalikku voolupiiramist.
- [ ] Mõõta toiteahelate pinged ja kontrollida adapteri sobivust.
- [ ] Katsetada kogu mängulauda päris Arduino Uno R3-ga ja märkida tulemused.
- [ ] Uuendada skeeme, kui füüsilised ühendused on kokkupaneku käigus muutunud.
- [ ] Lisada valmis prototüübi foto ja vajadusel demovideo.

**Seotud failid:** [komponentide loetelu](../hardware/komponentide-loetelu.md), [kokkupanekujuhend](../hardware/kokkupaneku-juhend.md), `src/` (Arduino lähtekood), `3d-model/` (korpuse failid).

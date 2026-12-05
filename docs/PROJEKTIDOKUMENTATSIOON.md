# Arduino Mängulaud

**Õppeaine:** IFI6203.DT Robootika  
**Autorid:** Marcus Puust, Jan Aaron Einloo  
**Semester:** 2026 sügis  
**Dokumentatsiooni alus:** Arduino Mängulaud v1.3.1 (`src/Arduino_Mangulaud_v1_3_1.ino`; Simon Says v1, Reaction Solo v2 ja Reaction Multiplayer v1) ning füüsiline prototüüp.

> **Staatus:** mängurežiimide loogikat on kontrollitud Wokwi simulaatoris. Füüsiline mängulaud on kokku pandud ning kõik komponendid (LCD, pöördkooder, helimoodul, neli nuppu ja MOSFET-idega juhitud LED-id) on päris Arduino Uno R3-ga testprogrammide abil kontrollitud. Tervikprogramm v1.3.1 on füüsilisel mängulaual testitud ja kõik kolm mängurežiimi töötavad.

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
| KY-040 vajutus | Üks vajutus ja topeltvajutus (kaks vajutust 400 ms jooksul) | SW A1, `INPUT_PULLUP` |

Nuppude kontaktipõrget filtreeritakse tarkvaraliselt **25 ms**. Reaktsiooniaeg arvutatakse Arduino `millis()` ajatempli abil; `millis()` on sisemine ajastusfunktsioon, mitte eraldi füüsiline andur. Koodis kasutatakse juhuslikkuse algväärtuse seadmiseks vaba analoogsisendi A0 lugemit.

## Väljundite loetelu

| Väljund | Milleks kasutatakse | Ühendus |
|---|---|---|
| Neli arcade-nupu 12 V LED-i | Simon Says'i jada esitamine, nupuvajutuse tagasiside, reaktsioonimängu stardisignaal, võitja/vea tähistamine | Arduino D6–D9 juhivad IRLZ44N MOSFET-ide väravaid; LED-id saavad toite Arduino VIN-viigult (9 V adapteriga ~8 V) |
| KY-006 passiivne piesomoodul | Iga nupu iseloomulik heli, menüühelid, stardi-, vea-, võidu- ja rekordiefektid | S → D10, keskmine → 5 V, − → GND |
| LCD 20×4 (PCF8574 I²C-mooduliga) | Menüü, mängu tüüp ja raskusaste, tase, reageerimisaeg ning tulemused | SDA A4, SCL A5; 5 V ja GND; koodis esialgne aadress `0x27` |

v1.3.1 kood on kohandatud 20×4 LCD jaoks, kuid olemasolevad menüü- ja tulemusteated kasutavad peamiselt **kahte esimest rida**. Alumiste ridade kasutamine on võimalik hilisem täiendus.

## Nõuded loodavale seadmele

### Üldised nõuded

- Arduino käivitamisel ilmub LCD-le peamenüü, kus saab valida **Simon Says** või **Reaction Game**.
- Reaction Game'i alammenüüs saab valida **Solo (5 katset)** või **Multiplayer**.
- Multiplayeri valimisel saab määrata osalejate arvu **2–4**.
- Enne mängu alustamist saab valida raskusastme **Lihtne / Keskmine / Raske**.
- KY-040 keeramine muudab menüüvalikut; **üks vajutus** kinnitab valiku ja **topeltvajutus** (kaks vajutust 400 ms jooksul) viib menüüs sammu tagasi. Mängu ajal ja lõpptulemuse ekraanil viib topeltvajutus peamenüüsse; lõpptulemuse ekraanil alustab üks vajutus sama mängu uuesti.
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
| IRLZ44N N-kanaliga logic-level MOSFET | 4 | 12 V LED-ide lülitamine Arduino 5 V juhtsignaaliga |
| 120 Ω värava jadatakisti ja 10 kΩ allatõmbetakisti | Kumbagi 4 | MOSFET-i väravaahela juhtimine ning kindel väljalülitatud olek |
| 9 V / 1,9 A alalisvooluadapter, 5,5×2,1 mm (+ keskel) | 1 | Arduino ja LED-ide toide DC-pesa kaudu |
| Breadboard ja ühendusjuhtmed | 1 komplekt | Komponentide ühendamine ja katsetamine |
| 3D-prinditud korpus ja kaas | 1 komplekt | Nelja nupu ja elektroonika paigutus umbes 210 × 230 mm korpuses |

MOSFET-i mudel (IRLZ44N), selle jalgade järjestus, KY-006 kontaktid ja adapteri sobivus on füüsilisel prototüübil kontrollitud. 120 Ω ja 10 kΩ takistid kuuluvad MOSFET-i väravaahelasse; LED-i voolupiiramine on arcade-nupu LED-moodulis.

## Valmis prototüüp

<p align="center"><img src="../media/mangulaud_pealt.jpg" alt="Mängulaud pealtvaates, LCD-l peamenüü" width="480"></p>

| USB- ja toitepesa | Külgvaade | Külgvaade LCD poolt |
|---|---|---|
| <img src="../media/mangulaud_pordid.jpg" alt="USB- ja DC-pesa korpuse küljel" width="260"> | <img src="../media/mangulaud_kulg.jpg" alt="Mängulaud külgvaates ventilatsiooniavadega" width="260"> | <img src="../media/mangulaud_kulg_2.jpg" alt="Mängulaud külgvaates LCD poolt" width="260"> |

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
| Piesomooduli juhtsignaal | D10 | Mooduli S-kontakt; keskmine 5 V, − GND |
| KY-040 CLK / DT / SW | D12 / D11 / A1 | SW kasutab `INPUT_PULLUP`-i |
| LCD I²C SDA / SCL | A4 / A5 | LCD toide 5 V ja GND, esialgne aadress `0x27` |

LED-juhtimisahelas ühendub IRLZ44N MOSFET-i **Source** GND-ga, **Drain** arcade-nupu LED− kontaktiga ning nupu **LED+** VIN-rööpaga. Iga värava ja GND vahel on 10 kΩ takisti. IRLZ44N jalgade järjestus on kirjaga poolt vaadates (jalad all) **G – D – S**.

Toiteks kasutatakse 9 V / 1,9 A adapterit, mis ühendatakse Arduino DC-pessa. LED-ide toiteahel kasutab Arduino VIN-viiku, mis annab adapteri pingest umbes 0,7 V vähem (ligikaudu 8 V). Sellest piisab 12 V LED-ide heledaks põlemiseks. **VIN ei ole stabiliseeritud väljund**; USB-toitel on VIN-il ainult umbes 4,5 V ja LED-id põlevad tuhmilt. 5 V ja VIN rööpad on breadboard'il eraldi; kõik ahelad kasutavad ühist GND-d.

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
    Loe pöördkooderi pööramine ning üks- ja topeltvajutus
    Uuenda mitteblokeerivat heli ajastust

    KUI olek on menüü:
        Keeramisega muuda mängu, mängijate arvu või raskusastet
        Ühe vajutusega kinnita valik või alusta mängu
        Topeltvajutusega liigu eelmisse menüüsse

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
        Üks pöördkooderi vajutus = sama mäng uuesti
        Topeltvajutus = tagasi peamenüüsse
```

Tarkvaras kasutatakse **olekumasinat**: korraga on aktiivne üks menüü või mängufaas. Ajastamisel kasutatakse peamiselt `millis()`-t, et heli, nupud ja mänguloogika ei vajaks pikki blokeerivaid `delay()`-käske. Heliefektid esitatakse järjestatud toonidena `tone()` abil.

## Testimine ja edasised kontrollid

**Simulaatoris kontrollitud:** Simon Says v1, Reaction Solo v2 ja Reaction Multiplayer v1 eraldi; ühise programmi menüü ja mängurežiimid on Wokwis testitud varasema kasutajatagasiside järgi. **Füüsilisel prototüübil kontrollitud:** LCD, KY-040 suund ja vajutused, neli nupusisendit, MOSFET-ide ja LED-ide töö, KY-006 helimoodul ning toide 9 V adapteriga.

**Tervikprogrammiga füüsiliselt testitud:** v1.3.1 menüü, Simon Says, Reaction Solo ja Reaction Multiplayer, reaktsiooniaegade mõõtmine ning retroheliefektid. Kõik toimis.

**Enne lõpliku esituse kinnitamist:**

- [x] Kinnitada MOSFET-ide mudel (IRLZ44N) ja Gate/Drain/Source viigustus.
- [x] Kinnitada KY-006 mooduli signaali-, toite- ja maakontakt.
- [x] Kontrollida adapteri sobivust (9 V / 1,9 A, + keskel).
- [x] Uuendada skeeme vastavalt füüsilistele ühendustele.
- [x] Katsetada kõiki mänge tervikprogrammiga päris Arduino Uno R3-ga.
- [x] Lisada valmis prototüübi fotod (seadme tööd näidatakse projekti esitlusel).

**Seotud failid:** [komponentide loetelu](../hardware/komponentide-loetelu.md), [kokkupanekujuhend](../hardware/kokkupaneku-juhend.md), `src/Arduino_Mangulaud_v1_3_1.ino` (põhiprogramm), `media/` (korpuse ja kaane STL-failid ning fotod).

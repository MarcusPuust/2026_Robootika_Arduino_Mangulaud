# Arduino Mängulaud – komponentide loetelu

Dokument kirjeldab Arduino Mängulaua ehitamiseks kasutatavaid elektroonikakomponente, toiteallikaid, ühendusmaterjale ja mehaanilisi detaile.

Mängulaud põhineb Arduino Uno R3 mikrokontrolleril ning sisaldab nelja LED-valgustusega arcade-nuppu, LCD-ekraani, pöördkooderit ja helimoodulit.

## 1. Elektroonilised põhikomponendid

| Komponent | Kogus | Otstarve |
|---|---:|---|
| Arduino Uno R3 | 1 | Kogu mängulaua juhtimine ja mänguloogika |
| Arcade-nupp 12 V LED-iga (kollane, roheline, sinine, punane) | 4 | Mängijate sisendid ja visuaalne tagasiside |
| LCD 20×4 I²C-mooduliga (PCF8574) | 1 | Menüüde, mänguseisu ja tulemuste kuvamine |
| KY-040 pöördkooder | 1 | Menüüdes liikumine, valikute kinnitamine ja mängude taaskäivitamine |
| KY-006 helimoodul | 1 | Mängu- ja menüühelide esitamine |
| Breadboard 55×83 mm, 30 rida | 1 | Komponentide ja ühenduste koondamine |
| MOSFET 2N7000 või BS170 | 4 + 1 varu | 12 V LED-valgustuse lülitamine Arduino 5 V juhtsignaalidega |
| Takisti 120 Ω | 4 | MOSFET-ide värava jadatakistid |
| Takisti 10 kΩ | 4 | MOSFET-ide värava allatõmbetakistid |
| Toiteadapter 12 V / 1 A, 5,5×2,1 mm, keskel positiivne | 1 | Arduino ja LED-valgustuse toitmine |
| USB A–B kaabel | 1 | Programmi laadimine ja arendusaegne ühendus arvutiga |

## 2. Ühendusmaterjalid ja töövahendid

| Komponent | Kogus |
|---|---:|
| Dupont M–M ühendusjuhe 20 cm | 14 |
| Dupont M–M ühendusjuhe 30 cm | 2 |
| Dupont F–M ühendusjuhe 20 cm | 12 |
| Dupont M–M ühendusjuhe 10 cm | 16 |
| Termokahanev rüüs 6 mm | Umbes 10 cm |
| Termokahanev rüüs 4 mm | Umbes 10 cm |
| Jootekolb ja jootetina | Vajaduse järgi |

Ühendusjuhtmete pikkused ja kogused võivad lõpliku kokkupaneku käigus muutuda. Eelkõige võib arcade-nuppude ühendamiseks vaja minna pikemaid juhtmeid, kuna nupud paiknevad korpuse nurkades.

## 3. Korpus ja mehaanilised komponendid

| Komponent | Kogus | Otstarve |
|---|---:|---|
| 3D-prinditud korpus ja kaas (210×230 mm) | 1 komplekt | Komponentide paigutamine ja kaitsmine |
| Kruvi M3×12 | 8 | Komponentide ja korpuse kinnitamine |
| Seib M3 | 4 | Kinnituste toetamine |
| Ketasmagnet N52, 10×3 mm | 8 | Korpuse kinnituste lahendus |
| Kiirliim Super Attak Gel | 1 | Magnetite ja detailide kinnitamine |
| Kahepoolne vahtteip või kuumliim | Vajaduse järgi | Helimooduli ja väiksemate komponentide kinnitamine |

## 4. Komponentide valiku põhjendused

**Arduino Uno R3**

Valiti, kuna see on kursusel kasutatav mikrokontroller, millel on piisavalt sisend- ja väljundviike mängulaua juhtimiseks. Arduino toetab vajalikke teeke LCD-ekraani, ajastuse ja heliefektide jaoks.

**LED-valgustusega arcade-nupud**

Neli suuremat arcade-nuppu võimaldavad mugavat ja intuitiivset mängimist. Sisseehitatud LED-valgustus annab visuaalset tagasisidet ning eri värvid aitavad Simon Says'i järjestusi eristada.

**MOSFET-id ja takistid**

Kuna arcade-nuppude LED-valgustus vajab 12 V toidet, juhitakse seda eraldi MOSFET-lülitusahelate kaudu. Arduino 5 V väljundid juhivad MOSFET-ide väravaid, mitte ei toida 12 V LED-e otse.

120 Ω takistid asuvad väravaahelas ning 10 kΩ takistid hoiavad MOSFET-id väljalülitatuna, kui juhtsignaal puudub. Need takistid ei asenda LED-ide vajalikku voolupiiramist.

**LCD 20×4 I²C**

Ekraan kuvab mängude menüüsid, raskusastmeid, tulemusi ja muud mänguinfot. I²C ühendus võimaldab ekraani juhtida kahe andmesiiniga, jättes rohkem Arduino viike teiste komponentide jaoks.

**KY-040 pöördkooder**

Pöördkooder võimaldab navigeerida menüüdes ja valida mängurežiime ning raskusastmeid. Sisseehitatud vajutusnuppu kasutatakse valikute kinnitamiseks, mängude alustamiseks ja menüüsse naasmiseks.

**KY-006 helimoodul**

Passiivne piesomoodul võimaldab Arduino abil genereerida eri sagedusega helisignaale. Seda kasutatakse mängusündmuste ja retro-arcade'i stiilis heliefektide esitamiseks.

**3D-prinditud korpus**

Korpus on projekteeritud mängulaua elektroonika ja nelja arcade-nupu paigutamiseks. Komponentide asukohad on planeeritud nii, et mängulauda oleks mugav kasutada ja vajadusel hooldada.

## 5. Toide ja elektrilised ühendused

Mängulaual kasutatakse kahte pingetaset:

- **5 V:** Arduino loogika, LCD-ekraan, pöördkooder ja muud sobivad moodulid.
- **12 V:** arcade-nuppude LED-valgustus MOSFET-lülitusahelate kaudu.

Arduino ja LED-valgustuse ahelatel on ühine GND-ühendus.

Väline 12 V adapter ühendatakse Arduino Uno DC-pesasse. Planeeritud lahenduses kasutatakse adapterist saabuvat pinget ka LED-valgustuse toitmiseks VIN-ühenduse kaudu.

Enne lõplikku kasutuselevõttu tuleb kontrollida adapteri sobivust, LED-moodulite voolutarvet, MOSFET-ide täpset viigustust ja ühenduste polaarsust.

USB kaudu toites ei ole VIN-ühendusel tagatud 12 V.

## 6. Märkused

- MOSFET-ide täpne mudel (2N7000 või BS170) ja jalgade järjestus tuleb kinnitada vastavalt kasutatud komponentidele.
- KY-006 mooduli tegelikud kontaktid tuleb füüsiliselt kontrollida, kuna kasutatava mooduli tähistused võivad tavapärasest erineda.
- Arcade-nuppude 12 V LED-moodulite sisemine voolupiiramine tuleb üle kontrollida.
- Komponentide lõplikud mudelinumbrid ja andmelehtede lingid täiendatakse pärast füüsilise prototüübi kontrollimist.
- Juhtmete pikkused, kinnitused ja mõned mehaanilised detailid võivad kokkupaneku käigus muutuda.

## 7. Seotud failid

- `hardware/wiring-diagram.png` – elektriline ühendusskeem
- `hardware/breadboard-paigutus.png` – breadboard'i ühenduste paigutus
- `3d-model/` – korpuse 3D-mudelid
- `src/` – Arduino programmi lähtekood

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
| MOSFET IRLZ44N (N-kanal, logic-level, TO-220) | 4 | LED-valgustuse lülitamine Arduino 5 V juhtsignaalidega |
| Takisti 120 Ω | 4 | MOSFET-ide värava jadatakistid |
| Takisti 10 kΩ | 4 | MOSFET-ide värava allatõmbetakistid |
| Toiteadapter 9 V / 1,9 A, 5,5×2,1 mm, keskel positiivne | 1 | Arduino ja LED-valgustuse toitmine |
| USB A–B kaabel | 1 | Programmi laadimine ja arendusaegne ühendus arvutiga |

## 2. Ühendusmaterjalid ja töövahendid

| Komponent | Kogus |
|---|---:|
| Dupont-ühendusjuhtmed M–M ja F–M (enamasti 50 cm, osaliselt 20 cm) | Vajaduse järgi |
| Termokahanev rüüs 6 mm | Umbes 10 cm |
| Termokahanev rüüs 4 mm | Umbes 10 cm |
| Jootekolb ja jootetina | Vajaduse järgi |

Arcade-nuppude juhtmetel on üks ots ära lõigatud ja joodetud nupu klemmi külge ning kaetud termokahaneva rüüsiga. Juhtmete värvid: **LED+ punane**, **LED− must**, **lüliti COM ja NO valge**.

Kaane küljes olevate komponentide (nupud, LCD, pöördnupp, helimoodul) juhtmed peavad olema piisavalt pikad, et kaant saaks kokkupanekul korpuse kõrvale avada. Juhtmed on grupeeritud kimpudeks ja kinnitatud korpuse külge tõmbekaitseks.

## 3. Korpus ja mehaanilised komponendid

| Komponent | Kogus | Otstarve |
|---|---:|---|
| 3D-prinditud korpus ja kaas (210×230 mm) | 1 komplekt | Komponentide paigutamine ja kaitsmine |
| Kruvi M3×12 | 8 | Komponentide ja korpuse kinnitamine |
| Seib M3 | 4 | Kinnituste toetamine |
| Ketasmagnet N52, 10×3 mm | 8 | Korpuse kinnituste lahendus |
| Kiirliim (Super Attak Gel / Moment Super) | 1 | Magnetite kinnitamine |
| Kahepoolne vahtteip, kuumliim, isoleerteip | Vajaduse järgi | Helimooduli kinnitamine, juhtmete kinnitamine ja grupeerimine |

## 4. Komponentide valiku põhjendused

**Arduino Uno R3**

Valiti, kuna see on kursusel kasutatav mikrokontroller, millel on piisavalt sisend- ja väljundviike mängulaua juhtimiseks. Arduino toetab vajalikke teeke LCD-ekraani, ajastuse ja heliefektide jaoks.

**LED-valgustusega arcade-nupud**

Neli suuremat arcade-nuppu võimaldavad mugavat ja intuitiivset mängimist. Sisseehitatud LED-valgustus annab visuaalset tagasisidet ning eri värvid aitavad Simon Says'i järjestusi eristada.

**MOSFET-id ja takistid**

Arcade-nuppude LED-id on ette nähtud 12 V toiteks, seega ei saa Arduino 5 V väljundid neid otse toita. Iga LED-i lülitab eraldi IRLZ44N MOSFET. IRLZ44N on *logic-level* tüüpi, mis tähendab, et see lülitub Arduino 5 V juhtsignaaliga täielikult sisse.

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

- **5 V:** Arduino loogika, LCD-ekraan, pöördkooder ja helimoodul (Arduino 5V viik).
- **VIN (~8 V):** arcade-nuppude LED-valgustus MOSFET-lülitusahelate kaudu.

9 V / 1,9 A toiteadapter ühendatakse Arduino Uno DC-pesasse. LED-ide toide võetakse Arduino VIN-viigult, mis annab adapteri pingest umbes 0,7 V vähem (Arduino kaitsedioodi tõttu), seega ligikaudu 8 V. Sellest piisab 12 V LED-ide heledaks põlemiseks. VIN ei ole stabiliseeritud väljund.

Kõikidel ahelatel on ühine GND. Breadboard'i vasak ja parem GND-rööbas on omavahel ühendatud.

USB-toitel saab VIN-ist ainult umbes 4,5 V, mistõttu LED-id põlevad siis tuhmilt. USB-kaablit on vaja ainult programmi üleslaadimiseks; valmis mängulaud töötab ainult adapteri toitel.

Kui hiljem kasutada 12 V adapterit, lähevad LED-id eredamaks. Ühendusi muutma ei pea.

## 6. Märkused

- Kõik komponendid on füüsiliselt kontrollitud ja testprogrammidega testitud.
- KY-006 helimooduli kontaktid vastavad plaadi tähistustele: **S → D10**, keskmine → 5 V, **− → GND**.
- IRLZ44N jalgade järjestus on kirjaga poolt vaadates (jalad all) **G – D – S**. Metallplaat on ühendatud drain'iga ega tohi puudutada teisi metallosi.
- LCD I²C-mooduli taustvalgustuse jumper (LED-piigid) peab olema peal.

## 7. Seotud failid

- `hardware/kokkupaneku-juhend.md` – samm-sammuline kokkupanekujuhend
- `hardware/wiring-diagram.png` – elektriline ühendusskeem
- `hardware/breadboard-paigutus.png` – breadboard'i ühenduste paigutus
- `hardware/korpuse-paigutus.png` – komponentide paigutus korpuses
- `media/` – korpuse ja kaane 3D-mudelid (STL)
- `src/Arduino_Mangulaud_v1_3_1.ino` – Arduino põhiprogramm

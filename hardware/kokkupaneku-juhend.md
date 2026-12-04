# Arduino Mängulaud – kokkupanekujuhend

**Staatus:** füüsilise prototüübi kokkupaneku ja katsetamise juhend. Ühendused põhinevad meeskonna Notioni skeemidel ning Arduino Mängulaud **v1.2** koodi viiguseadistustel. Üksikkomponente on katsetatud, kuid kogu mängulauda v1.2 programmiga ei ole siinse juhendi koostamise ajaks kinnitatud täielikult testituks.

## Skeemid

- [Elektriline ühendusskeem](wiring-diagram.png)
- [Breadboard'i detailne paigutus](breadboard-paigutus.png)
- [Komponentide paigutus korpuses](korpuse-paigutus.png)
- [Komponentide loetelu](komponentide-loetelu.md)

Need skeemid kirjeldavad **planeeritud lahendust**, mitte elektriliselt lõplikult kontrollitud seadme mõõdistusi. Eriti vajavad kinnitamist MOSFET-ide viigustus, KY-006 mooduli kontaktid ning 12 V LED-moodulite voolupiiramine.

## 1. Korpuse ja breadboard'i paigutus

- Korpus ja kaas: ligikaudu **210 × 230 mm**, 3D-prinditud.
- Ülemine vasak nupp: **kollane (1)**; ülemine parem: **roheline (2)**; alumine vasak: **sinine (3)**; alumine parem: **punane (4)**.
- Breadboard (55 × 83 mm) asub korpuse keskosas Arduino kõrval; **rida 1 on tagaseina**, rida 30 esiseina pool.
- Vasakpoolsed toiterööpad on **5 V ja GND** (Arduino pool); parempoolsed **GND ja 12 V** (LCD pool).
- Kontrolli multimeetriga, kas breadboard'i rööpad on kogu pikkuses ühendatud. Katkestatud rööbaste korral lisa vajalikud ühendussillad.

## 2. Arduino Uno R3 viigijaotus

| Komponent | Arduino viik | Ühendus või märkus |
|---|---|---|
| Arcade-nupp 1, kollane | D2 | Lüliti NO; lüliti COM → GND |
| Arcade-nupp 2, roheline | D3 | Lüliti NO; lüliti COM → GND |
| Arcade-nupp 3, sinine | D4 | Lüliti NO; lüliti COM → GND |
| Arcade-nupp 4, punane | D5 | Lüliti NO; lüliti COM → GND |
| LED-juhtimine 1–4 | D6, D7, D8, D9 | MOSFET-i Gate'i kaudu, **mitte otse 12 V LED-ile** |
| KY-006 helimooduli signaal | D10 | Kontaktide tegelik tähendus tuleb kinnitada |
| KY-040 CLK | D12 | Pöördkooderi kanal |
| KY-040 DT | D11 | Pöördkooderi kanal |
| KY-040 SW | A1 | Vajutus, `INPUT_PULLUP` |
| LCD 20×4 SDA | A4 / SDA | I²C andmed |
| LCD 20×4 SCL | A5 / SCL | I²C kell |
| LCD VCC / GND | 5 V / GND | Ekraani toide |

**Kood:** `src/` kaustas peab olema sama viigijaotusega terviklik programm. Praegu on viitevormiks *Arduino Mängulaud v1.2* (LCD 20×4, aadress 0x27, KY-040 CLK D12 ja DT D11).

## 3. Enne pingestamist

1. Ühenda välised toiteallikad lahti. Kontrolli, et 5 V, GND ja 12 V rööpad ei oleks omavahel lühises.
2. Tuvasta iga kasutatud MOSFET-i **täpne mudel ja tootja viigustus**. 2N7000 ja BS170 Drain'i / Source'i asetus võib olla erinev. Ära eelda, et sama füüsiline jalgade asend sobib mõlemale.
3. Selgita välja, kas 12 V arcade-nuppude LED-id on 12 V tööks juba voolupiiratud ning milline on nende nimivool.
4. Kontrolli KY-006 mooduli viigustust füüsilise plaadi põhjal. Notioni skeemis on `S → GND`, keskmine `→ 5 V`, `− → D10`, mis erineb tavapärastest KY-006 tähistustest. **Ära kasuta neid ühendusi kinnitamata.**
5. Kontrolli 12 V adapteri polaarsust (+ keskel), nimivoolu ja pistiku sobivust. Ära eelda USB-toitel 12 V olemasolu VIN-il.

## 4. Kokkupaneku tööjärjekord

### Samm 1. Ühised toiterööpad

Planeeritud paigutuse järgi läheb Arduino **5V → vasak 5 V rööbas**, **GND → vasak GND rööbas** ning ühine GND ühendatakse sillaga parema GND-rööpaga. Parempoolne 12 V rööbas on planeeritud saama toidet Arduino **VIN**-ühendusest juhul, kui Arduino DC-pessa on ühendatud sobiv väline adapter.

**Esialgsed 5 V loogikatestid:** kasuta USB-toidet ja ära eelda 12 V LED-valgustuse töötamist. 12 V ahela pingestamine jäta hilisemasse etappi.

### Samm 2. LCD 20×4 I²C

- `VCC → 5 V`, `GND → GND`, `SDA → A4 / SDA`, `SCL → A5 / SCL`.
- v1.2 koodis on LCD seadistus **20 veergu, 4 rida, I²C aadress 0x27**.
- Test: LCD näitab menüüteksti; kui ekraan on tühi, kontrolli aadressi, kontrastsust ja ühendusi.

### Samm 3. KY-040 pöördkooder

- `+ → 5 V`, `GND → GND`, `CLK → D12`, `DT → D11`, `SW → A1`.
- Test: keeramine muudab menüüvalikut; lühike vajutus kinnitab ja pikk (~2 s) käivitab vastava tagasimineku/taaskäivituse funktsiooni.

### Samm 4. KY-006 helimoodul

- v1.2 programm kasutab heli juhtimiseks **D10**.
- Notioni ühenduses on sildid väidetavalt vahetuses: `S → GND`, keskmine `→ 5 V`, `− → D10`. **See on kontrollimist vajav märkus, mitte kinnitatud ühendamisjuhis.**
- Testi moodulit alles siis, kui selle tegelikud toite-, maa- ja signaalikontaktid on kinnitatud; seejärel kontrolli retroheliefekte.

### Samm 5. Nelja nupu lülitikontaktid

- Iga arcade-nupu `COM → GND` ja `NO → D2 / D3 / D4 / D5` vastavalt ülalolevale tabelile.
- `NC` jääb kasutamata, kui nupp kasutab COM/NO/NC kontakte.
- Test: igale nupule vajutades registreerib Arduino ühe vajutuse. Kood kasutab `INPUT_PULLUP`-i ja kontaktipõrke filtreerimist.

### Samm 6. LED-ide MOSFET-juhtimine

Iga LED jaoks on eraldi N-kanaliga MOSFET-ahel:

- Arduino `D6 / D7 / D8 / D9 → 120 Ω → MOSFET Gate`.
- `Gate → 10 kΩ → GND` (allatõmbetakisti).
- `MOSFET Source → GND`.
- `MOSFET Drain → arcade-nupu LED−`.
- `arcade-nupu LED+ → 12 V rööbas`, **kui LED-moodul on ette nähtud 12 V toiteks ja selle voolupiiramine on kinnitatud**.

Planeeritud breadboard'i asukohad (eeldavad skeemi konkreetset MOSFET-i jalgade paigutust):

| Nupp | MOSFET-i read | 120 Ω | Arduino Gate'i juhtviik | LED− ühendus |
|---|---|---|---|---|
| 1, kollane | 6–8 | d7 → g7 | D6 | j6 |
| 2, roheline | 2–4 | d3 → g3 | D7 | j2 |
| 3, sinine | 20–22 | d21 → g21 | D8 | j20 |
| 4, punane | 25–27 | d26 → g26 | D9 | j25 |

10 kΩ allatõmbetakisti ühendub iga MOSFET-i Gate'ist ühisesse GND-rööpasse. Ridade paigutus on **Notioni algskeemi järgi**, mitte kinnitatud universaalne 2N7000/BS170 paigutus. Kontrolli iga rea elektrilist ühendust ja MOSFET-i tegelikku orientatsiooni enne pingestamist.

### Samm 7. 12 V toite katsetamine

Pärast polaarsuse, lühiste, MOSFET-ide ja LED-moodulite üle kontrollimist ühendatakse kavandatud 12 V / 1 A, keskel positiivse polaarsusega adapter Arduino DC-pessa. Planeeritud lahenduses võetakse LED-ide toide Arduino VIN-viigult, mis **ei ole stabiliseeritud 12 V väljund**; DC-pesa kaudu võib VIN-pinge olla adapteri pingest väiksem.

- Kontrolli mõõteriistaga tegelikku pinget 5 V, VIN/12 V ja GND vahel.
- Testi esmalt ühe LED-i lülitamist, seejärel kõiki nelja.
- Jälgi, et Arduino pingeregulaator ei kuumeneks liigselt, eriti 12 V sisendpinge korral.

### Samm 8. Tarkvara ja mängude testimine

1. Laadi Arduino Uno R3-le üks terviklik `.ino` programm (praegu **v1.2**), mitte kolm eraldi mänguprogrammi samas projektis.
2. Kontrolli peamenüüd ja KY-040 juhtimist.
3. Kontrolli **Simon Says** mängu: järjestus, nupuvajutused, tasemed ja veaheli.
4. Kontrolli **Reaction Solo** mängu: viis edukat katset, parim ja keskmine aeg, valestart ja vale nupp.
5. Kontrolli **Reaction Multiplayer** mängu: 2–4 mängijat, ühine stardisignaal, võitja ja valestart.
6. Kontrolli heliefekte, mängude vahetamist, taaskäivitamist ning pikka vajutust.

## 5. Enne lõplikuks märkimist kinnitada

- [ ] MOSFET-ide tegelik mudel ja viigustus vastab ühendustele.
- [ ] KY-006 toite-, maa- ja signaalikontaktid on füüsiliselt kontrollitud.
- [ ] LED-moodulitel on nõuetekohane 12 V voolupiiramine; voolutarve on mõõdetud või andmelehelt kinnitatud.
- [ ] 12 V adapteri ja Arduino VIN/5 V toiteahela pinged on kontrollitud.
- [ ] Breadboard'i GND- ja toiterööpad on kontrollitud.
- [ ] LCD ning pöördenupu tegelikud viigud on v1.2 koodiga kooskõlas.
- [ ] Kogu mängulaud on füüsiliselt testitud ning probleemid/täiendused dokumenteeritud.
- [ ] Lõplikud juhtmepikkused, ühendused ja korpuse kinnitused on fikseeritud.

Kui füüsilise katsetamise käigus skeemis ühendusi muudetakse, tuleb uuendada ka kolme skeemipilti ja käesolevat juhendit.

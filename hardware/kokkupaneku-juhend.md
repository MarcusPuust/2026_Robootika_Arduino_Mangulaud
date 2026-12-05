# Arduino Mängulaud – kokkupanekujuhend

**Staatus:** füüsiline prototüüp on selle juhendi järgi kokku pandud ja testitud. Põhiprogramm `src/Arduino_Mangulaud_v1_3_1.ino` töötab päris mängulaual kõigi kolme mängurežiimiga.

## Skeemid

- [Elektriline ühendusskeem](wiring-diagram.png)
- [Breadboard'i detailne paigutus](breadboard-paigutus.png)
- [Komponentide paigutus korpuses](korpuse-paigutus.png)
- [Komponentide loetelu](komponentide-loetelu.md)

## 1. Korpuse ja breadboard'i paigutus

- Korpus ja kaas: ligikaudu **210 × 230 mm**, 3D-prinditud.
- Nupud: ülemine vasak **kollane (1)**, ülemine parem **roheline (2)**, alumine vasak **sinine (3)**, alumine parem **punane (4)**.
- Arduino Uno R3 on korpuse vasakus servas, USB- ja DC-pesa vasaku seina poole. Kinnitus 4 × M3×12 kruviga.
- Breadboard (55 × 83 mm, 30 rida) asub Arduino kõrval korpuse keskel. **Rida 1 on tagaseina** (helimooduli) pool, rida 30 esiseina pool.
- Rööpad:

| Pool | + rööbas | − rööbas |
|---|---|---|
| Vasak (Arduino pool) | välimine → **5 V** | sisemine → **GND** |
| Parem (LCD pool) | sisemine → **VIN** | välimine → **GND** |

Kahte + rööbast ei tohi omavahel ühendada. Rööbaste puhul on rea number ainult soovituslik, sest kogu rööbas on üks ühendus.

## 2. Arduino Uno R3 viigijaotus

| Arduino viik | Ühendus |
|---|---|
| D2 / D3 / D4 / D5 | Nupp 1 / 2 / 3 / 4 lüliti NO (`INPUT_PULLUP`) |
| D6 / D7 / D8 / D9 | 120 Ω kaudu MOSFET-i G (Nupp 1 / 2 / 3 / 4 LED) |
| D10 | KY-006 S |
| D11 | KY-040 DT |
| D12 | KY-040 CLK |
| A1 | KY-040 SW |
| SDA (A4) / SCL (A5) | LCD SDA / SCL |
| 5V | vasak + rööbas |
| GND | vasak − rööbas |
| VIN | parem + rööbas |
| DC-pesa | 9 V / 1,9 A adapter (+ keskel) |
| Vabad | D13, A0, A2, A3 |

## 3. Kokkupaneku tööjärjekord

Ühenda juhtmed siis, kui USB ja adapter on lahti. Pärast iga sammu tee test.

### Samm 1. Toide breadboard'ile

1. Arduino **5V** → vasak **+** rööbas (välimine)
2. Arduino **GND** (POWER poolelt) → vasak **−** rööbas (sisemine)
3. **GND sild:** vasak **−** rööbas ↔ parem **−** rööbas (välimine)
4. Arduino **VIN** → parem **+** rööbas (sisemine), juhe käib ümber breadboard'i esiotsa

Test: ühenda USB, Arduino ON-tuli peab põlema.

### Samm 2. LCD 20×4 I²C

| LCD viik | → Kuhu |
|---|---|
| GND | vasak − rööbas |
| VCC | vasak + rööbas |
| SDA | Arduino SDA (AREF kõrval) või A4 |
| SCL | Arduino SCL või A5 |

LCD: 20 veergu, 4 rida, I²C aadress **0x27**, teek LiquidCrystal_I2C (Frank de Brabander). I²C mooduli taustvalgustuse jumper peab olema peal.

Test: ekraanile tuleb tekst. Kui taust põleb, aga teksti pole, keera I²C mooduli kontrastsuse potentsiomeetrit.

### Samm 3. KY-040 pöördkooder

| KY-040 viik | → Kuhu |
|---|---|
| GND | vasak − rööbas |
| + | vasak + rööbas |
| SW | A1 |
| DT | D11 |
| CLK | D12 |

Test: keeramine muudab väärtust, vajutus registreeritakse. v1.3.1 programmis: üks vajutus kinnitab, kaks kiiret vajutust (400 ms) = samm tagasi / peamenüü.

### Samm 4. KY-006 helimoodul

| Mooduli viik | → Kuhu |
|---|---|
| S | D10 |
| keskmine (+) | vasak + rööbas |
| − | vasak − rööbas |

Moodul kinnitatakse kaane all olevasse rõngasse kahepoolse vahtteibi või kuumliimiga (teibis auk heliava kohal).

Test: kõlarist kostab toon.

### Samm 5. Nupud ja LED-id (MOSFET IRLZ44N)

Kõik neli MOSFET-i on breadboard'i veerus **h**, **kirjaga külg vasakule** (Arduino poole), metallplaat paremale. Nii on iga MOSFET-i jalad ülevalt alla **G – D – S**. Metallplaadid ei tohi omavahel ega muu metalliga kokku puutuda.

Iga nupu ahel:

- Arduino D6–D9 → G-rida veerg **a**
- **120 Ω:** G-rida veerg **d** → veerg **g** (üle keskvahe)
- **10 kΩ:** G-rida veerg **i** → parem − rööbas
- **S-juhe:** S-rida veerg **j** → parem − rööbas
- **LED− (must):** D-rida veerg **j**
- **LED+ (punane):** parem + rööbas
- **COM (valge):** − rööbas
- **NO (valge):** otse Arduino viiku

| Nupp | MOSFET-i read (G/D/S) | Arduino LED | 120 Ω | 10 kΩ | S-juhe | LED− | COM | NO |
|---|---|---|---|---|---|---|---|---|
| 1 kollane | h6 / h7 / h8 | D6 → a6 | d6 → g6 | i6 | j8 | j7 | vasak − | D2 |
| 2 roheline | h1 / h2 / h3 | D7 → a1 | d1 → g1 | i1 | j3 | j2 | parem − | D3 |
| 3 sinine | h19 / h20 / h21 | D8 → a19 | d19 → g19 | i19 | j21 | j20 | vasak − | D4 |
| 4 punane | h25 / h26 / h27 | D9 → a25 | d25 → g25 | i25 | j27 | j26 | parem − | D5 |

10 kΩ takisti ja S-juhe lähevad üle parema + rööpa välimisse − rööpasse; nende jalad ei tohi + rööbast puudutada.

Test: iga nupu vajutus süttib selle nupu LED ja kõlab toon.

### Samm 6. 9 V adapter

Ühenda 9 V / 1,9 A adapter (5,5×2,1 mm, + keskel) Arduino DC-pessa. LED-id saavad VIN-ilt ligikaudu 8 V ja põlevad eredalt. USB võib samal ajal ühendatud olla; programmi üleslaadimiseks on USB vajalik.

### Samm 7. Juhtmete kinnitamine ja kaas

1. Kinnita juhtmed alles siis, kui kõik on testitud.
2. Grupeeri kaane juhtmed kimpudeks (vasakud nupud, paremad nupud + LCD, pöördnupp + helimoodul) ja kinnita kimbud isoleerteibiga korpuse külge 3–5 cm enne breadboard'i või Arduinot (tõmbekaitse).
3. Arduino piigiribadel võib Dupont-pistikud kinnitada kuumliimiga pistiku plastosa ja piigiriba peale (mitte pesa sisse).
4. Magnetid (8 × 10×3 mm N52) liimitakse kiirliimiga enne juhtmete paigaldamist. Paarid märgitakse markeriga, kokku tõmbuvad pooled jäävad väljapoole. Liimil lastakse enne kaane pealepanekut kuivada mitu tundi.
5. Kaas pannakse kokku nagu raamat: kaas on avatuna korpuse kõrval, juhtmed ühendatakse ja kaas keeratakse üle tagaserva peale.

### Samm 8. Tarkvara ja mängude testimine

1. Laadi Arduino Uno R3-le `src/Arduino_Mangulaud_v1_3_1.ino`.
2. Kontrolli peamenüüd ja KY-040 juhtimist.
3. Kontrolli **Simon Says** mängu: järjestus, nupuvajutused, raskusastmed ja veaheli.
4. Kontrolli **Reaction Solo** mängu: viis edukat katset, parim ja keskmine aeg, valestart ja vale nupp.
5. Kontrolli **Reaction Multiplayer** mängu: 2–4 mängijat, ühine stardisignaal, võitja ja valestart.

## 4. Kontrollnimekiri

- [x] MOSFET-ide mudel (IRLZ44N) ja jalgade järjestus on kontrollitud.
- [x] KY-006 kontaktid on kontrollitud (S → D10, − → GND).
- [x] Adapter: 9 V / 1,9 A, + keskel, pistik sobib.
- [x] Breadboard'i rööpad ja GND sild on kontrollitud.
- [x] LCD, pöördnupp, helimoodul ja kõik neli nuppu koos LED-idega töötavad testprogrammidega.
- [x] Tervikprogramm v1.3.1 on füüsilisel mängulaual testitud ja kõik mängud töötavad.
- [ ] Juhtmed on lõplikult kinnitatud ja kaas suletud.

Kui ühendusi muudetakse, tuleb uuendada ka skeemipildid ja see juhend.

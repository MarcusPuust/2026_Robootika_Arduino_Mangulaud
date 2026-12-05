# Arduino Mängulaud

Arduino Mängulaud on interaktiivne elektrooniline mängulaud, mis on loodud Tallinna Ülikooli õppeaine **IFI6203.DT Robootika** iseseisva projektina.

Seade põhineb Arduino Uno R3 mikrokontrolleril ning võimaldab mängida kolme erinevat mängurežiimi, kasutades nelja LED-valgustusega arcade-nuppu. Mängulaud pakub visuaalset ja helilist tagasisidet ning selle juhtimine toimub LCD-ekraani ja pöördnupu abil.

Projekti eesmärk on luua mitmekülgne ja kasutajasõbralik elektrooniline mänguseade, milles on ühendatud programmeerimine, elektroonika ja 3D-modelleerimine.

## Valmis mängulaud

<p align="center"><img src="media/mangulaud_pealt.jpg" alt="Mängulaud pealtvaates, LCD-l peamenüü" width="480"></p>

| USB- ja toitepesa | Külgvaade | Külgvaade LCD poolt |
|---|---|---|
| <img src="media/mangulaud_pordid.jpg" alt="USB- ja DC-pesa korpuse küljel" width="260"> | <img src="media/mangulaud_kulg.jpg" alt="Mängulaud külgvaates ventilatsiooniavadega" width="260"> | <img src="media/mangulaud_kulg_2.jpg" alt="Mängulaud külgvaates LCD poolt" width="260"> |

## Mängurežiimid

### 1. Simon Says – mälumäng

Mängulaud näitab mängijale järjestikku süttivate nuppude ja helisignaalide kombinatsiooni. Mängija ülesanne on esitatud järjestus meelde jätta ning õigete nuppude vajutamisega korrata.

Iga edukalt läbitud vooru järel lisandub järjestusse üks uus samm. Mäng kestab seni, kuni mängija eksib või ületab vastamiseks ette nähtud ajalimiidi.

Valida saab kolme raskusastme vahel: lihtne, keskmine ja raske. Raskusaste mõjutab järjestuse esitamise kiirust ning vastamiseks antud aega.

### 2. Reaction Solo – reaktsioonitest

Ühe mängija reaktsioonikiiruse mõõtmise mäng.

Pärast juhusliku pikkusega ooteaega süttib üks neljast arcade-nupust ja kõlab stardiheli. Mängija peab võimalikult kiiresti vajutama vastavat nuppu.

Üks mäng koosneb viiest edukast katsest. Iga katse järel kuvatakse reaktsiooniaeg millisekundites ning mängu lõpus näidatakse parimat ja keskmist tulemust.

Vale nupu vajutamisel või valestardi korral tuleb katset korrata.

Mängul on kolm raskusastet, mis mõjutavad stardisignaalile eelnevat juhuslikku ooteaega.

### 3. Reaction Multiplayer – reaktsioonivõistlus

Kahe kuni nelja mängija reaktsioonikiiruse võistlus.

Igal mängijal on oma arcade-nupp. Pärast juhuslikku ooteaega süttivad kõigi osalevate mängijate nupud korraga ning kõlab stardiheli.

Vooru võidab mängija, kes vajutab pärast stardisignaali esimesena oma nuppu. LCD-ekraan näitab võitjat ja tema reaktsiooniaega.

Mäng tuvastab ka valestardid. Võrdsete mõõdetud aegade korral on võimalik viigitulemus.

## Kasutatav riistvara

| Komponent | Kogus |
|---|---:|
| Arduino Uno R3 | 1 |
| LED-valgustusega arcade-nupp (12 V) | 4 |
| LCD 20×4 I²C-ekraan | 1 |
| KY-040 pöördnupp | 1 |
| KY-006 helimoodul | 1 |
| MOSFET IRLZ44N | 4 |
| 120 Ω takisti | 4 |
| 10 kΩ takisti | 4 |
| Breadboard ja ühendusjuhtmed | 1 komplekt |
| Toiteadapter 9 V / 1,9 A (5,5×2,1 mm, + keskel) | 1 |
| 3D-prinditud korpus ja kaas | 1 komplekt |

Arcade-nuppude LED-id on ette nähtud 12 V toiteks, seega ei saa neid Arduino 5 V viikudest otse toita. LED-e lülitatakse IRLZ44N MOSFET-ide kaudu ning nende toide võetakse Arduino VIN-viigult. 9 V adapteriga jõuab LED-ideni ligikaudu 8 V, millest piisab hea heleduse jaoks.

Seadme korpus on 3D-prinditud ning selle mõõtmed on ligikaudu 210 × 230 mm.

## Tarkvara

Mängulaua programm on kirjutatud Arduino C++ keeles. Põhiprogramm on `src/Arduino_Mangulaud_v1_3_1.ino`; teised `src/` kausta failid on varasemad arendusversioonid.

Tarkvara sisaldab kolme mängurežiimi, ühist menüüsüsteemi, nuppude kontaktipõrke filtreerimist, juhuslike järjestuste ja ooteaegade genereerimist ning millisekunditäpsusega ajamõõtmist.

Mängulaual on retro-arcade'i stiilis heliefektid, mida esitatakse KY-006 passiivse piesomooduli abil.

Programmi ajastus põhineb peamiselt `millis()` funktsioonil, mis võimaldab hallata mängu olekuid, nupuvajutusi ja heliefekte ilma pikkade blokeerivate viivitusteta.

## Projekti failid

| Kaust | Sisu |
|---|---|
| `src/` | Arduino programmi lähtekood |
| `docs/` | Projekti dokumentatsioon |
| `hardware/` | Komponentide loetelu, kokkupanekujuhend ja ühendusskeemid |
| `media/` | Korpuse ja kaane 3D-mudelid (STL) ning valmis mängulaua fotod |

## Arendus ja testimine

Mängulaua kolme mängurežiimi on arendatud ja testitud Wokwi Arduino simulaatoris. See võimaldas kontrollida mänguloogikat, LCD-ekraani, nuppude, LED-ide ja heliefektide toimimist enne füüsilise prototüübi valmimist.

Füüsiline mängulaud on kokku pandud ning kõik komponendid (LCD, pöördnupp, helimoodul, neli nuppu ja MOSFET-idega juhitud LED-id) on päris Arduino Uno R3-ga testprogrammide abil kontrollitud.

Tervikprogramm v1.3.1 on füüsilisel mängulaual testitud ning kõik kolm mängurežiimi, menüü, LED-id ja heliefektid töötavad.

## Projekti autorid

**Marcus Puust** ja **Jan Aaron Einloo**

Tallinna Ülikool – Digitehnoloogiate instituut

Õppeaine: IFI6203.DT Robootika

Semester: 2026 sügis

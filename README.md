# Arduino Mängulaud

Arduino Mängulaud on interaktiivne elektrooniline mängulaud, mis on loodud Tallinna Ülikooli õppeaine **IFI6203.DT Robootika** iseseisva projektina.

Seade põhineb Arduino Uno R3 mikrokontrolleril ning võimaldab mängida kolme erinevat mängurežiimi, kasutades nelja LED-valgustusega arcade-nuppu. Mängulaud pakub visuaalset ja helilist tagasisidet ning selle juhtimine toimub LCD-ekraani ja pöördnupu abil.

Projekti eesmärk on luua mitmekülgne ja kasutajasõbralik elektrooniline mänguseade, milles on ühendatud programmeerimine, elektroonika ja 3D-modelleerimine.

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
| MOSFET 2N7000 / BS170 | 4 |
| 120 Ω takisti | 4 |
| 10 kΩ takisti | 4 |
| Breadboard ja ühendusjuhtmed | 1 komplekt |
| 12 V toiteadapter | 1 |
| 3D-prinditud korpus ja kaas | 1 komplekt |

Arcade-nuppude LED-valgustust juhitakse MOSFET-ide kaudu, kuna LED-id töötavad 12 V pingega, kuid Arduino kasutab 5 V juhtsignaale.

Seadme korpus on 3D-prinditud ning selle mõõtmed on ligikaudu 210 × 230 mm.

## Tarkvara

Mängulaua programm on kirjutatud Arduino C++ keeles.

Tarkvara sisaldab kolme mängurežiimi, ühist menüüsüsteemi, nuppude kontaktipõrke filtreerimist, juhuslike järjestuste ja ooteaegade genereerimist ning millisekunditäpsusega ajamõõtmist.

Mängulaual on retro-arcade'i stiilis heliefektid, mida esitatakse KY-006 passiivse piesomooduli abil.

Programmi ajastus põhineb peamiselt `millis()` funktsioonil, mis võimaldab hallata mängu olekuid, nupuvajutusi ja heliefekte ilma pikkade blokeerivate viivitusteta.

## Projekti failid

| Kaust | Sisu |
|---|---|
| `src/` | Arduino programmi lähtekood |
| `docs/` | Projekti dokumentatsioon |
| `hardware/` | Komponentide loetelu ja ühendusskeemid |
| `3d-model/` | Mängulaua 3D-mudelid |

## Arendus ja testimine

Mängulaua kolme mängurežiimi on arendatud ja testitud Wokwi Arduino simulaatoris. See võimaldas kontrollida mänguloogikat, LCD-ekraani, nuppude, LED-ide ja heliefektide toimimist enne füüsilise prototüübi valmimist.

Füüsilise seadme elektroonikakomponente on esmalt kontrollitud eraldi testprogrammidega.

Järgmine etapp on tervikliku programmi testimine päris Arduino Uno R3 ja mängulaua komponentidega ning vajadusel tarkvara ja ühenduste täiendamine.

## Projekti autorid

**Marcus Puust** ja **Jan Aaron Einloo**

Tallinna Ülikool – Digitehnoloogiate instituut

Õppeaine: IFI6203.DT Robootika

Semester: 2026 sügis

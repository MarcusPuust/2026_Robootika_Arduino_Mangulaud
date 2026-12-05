/*
  Arduino Mangulaud v1.3.1 - poordenupu suund ja topeltvajutus 2026-12-05 - IFI6203.DT Robootika
  Simon Says v1 + Reaction Solo v2 + Reaction Multiplayer v1.

  Arduino Uno R3: nupud D2-D5 (INPUT_PULLUP), LED D6-D9,
  KY-006 D10, KY-040 CLK D12 / DT D11 / SW A1,
  LCD 20x4 I2C SDA A4 / SCL A5, aadress 0x27.
  Teek: LiquidCrystal_I2C (lcd.init() ja lcd.backlight()).
  LED D6-D9 juhib IRLZ44N MOSFET-gate sisendeid, MITTE 12 V LED-e otse.
  Kasutatud MOSFET: 4 x IRLZ44N (N-kanal, TO-220, G-D-S
  esikylje poolt vaadates, jalad all); 120 ohm gate jadatakisti ja
  10k ohm gate->GND allatombetakisti iga LED-i jaoks.
  KY-006 mooduli tootavas katselises yhenduses:
    plaadi 'S' -> D10; keskmine '+' -> 5V; plaadi '-' -> GND.
  12V LED+: VIN-i kaudu 12V sisendtoite roobas; LED- -> MOSFET Drain,
  Source -> GND. VIN EI OLE reguleeritud 12V valjund.
  LED-moodulite voolupiiramine ja koormuse sobivus kontrollida.
  Fuusilise prototyybi kogu manguloogika pole veel loplikult testitud.

  KY-040: PARIPAEVA = +1, VASTUPAEVA = -1 (kontrolli paris seadmel),
  yks vajutus = kinnita / lopus uus mang.
  Kaks kiiret vajutust (400 ms) = menyyus samm tagasi,
  poole mangu pealt ja lopuekraanilt = peamenyy.
  Pikka vajutust enam eraldi kasuna ei kasutata.
  Yhekordse vajutuse tuvastamine viibib kuni 400 ms.
*/
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <stdint.h>

// 1. YHINE RIISTVARA JA AJASTUS
// Fyysiline paigutus: 1 kollane YV, 2 roheline YP,
//                    3 sinine AV, 4 punane AP.
// Pin mapping on identne v1.2-ga. v1.3.1 muudab ainult
// poordenupu suunda; topeltvajutus ja mangureeglid ei muutu.
const byte COUNT = 4;
const byte BUTTON_PINS[COUNT] = {2, 3, 4, 5};
const byte LED_PINS[COUNT] = {6, 7, 8, 9};
const unsigned int NOTE_HZ[COUNT] = {523, 659, 784, 1047};

const byte PIEZO_PIN = 10;
const byte ENC_CLK = 12;
const byte ENC_DT = 11;
const byte ENC_SW = A1;

// Poordenupu fuusiline suund. 5.12 kasutaja tagasiside alusel
// poorame v1.3 dekooderi suuna vastupidiseks.
// Kui sinu konkreetne KY-040 tootab vastupidiselt, muuda true -> false.
const bool ENCODER_REVERSE_DIRECTION = true;

const byte LCD_COLS = 20;
LiquidCrystal_I2C lcd(0x27, LCD_COLS, 4);

const unsigned long DEBOUNCE_MS = 25;
// Kaks vajutust: teise vajutuse algus 400 ms jooksul esimese vabastamisest.
// Yhe vajutuse kinnitamine tuleb teadlikult selle aja lopus.
const unsigned long DOUBLE_CLICK_MS = 400;

const unsigned long MIN_WAIT_MS[3] = {3000, 2000, 1000};
const unsigned long MAX_WAIT_MS[3] = {5000, 4000, 4000};
const char* DIFFICULTY_NAMES[3] = {"Lihtne", "Keskmine", "Raske"};
const char DIFFICULTY_LETTERS[3] = {'L', 'K', 'R'};
byte difficulty = 1;

struct Button {
  byte pin;
  bool rawPressed;
  bool pressed;
  bool justPressed;
  bool justReleased;
  unsigned long rawChangedAt;
};

Button gameButtons[COUNT];
Button encoderButton;

void initButton(Button &b, byte pin, unsigned long now);
void updateButtonSample(Button &b, unsigned long now, bool raw);
void updateButton(Button &b, unsigned long now);

void initButton(Button &b, byte pin, unsigned long now) {
  b.pin = pin;
  pinMode(pin, INPUT_PULLUP);
  b.rawPressed = (digitalRead(pin) == LOW);
  b.pressed = b.rawPressed;
  b.justPressed = false;
  b.justReleased = false;
  b.rawChangedAt = now;
}

void updateButtonSample(Button &b, unsigned long now, bool raw) {
  b.justPressed = false;
  b.justReleased = false;
  if (raw != b.rawPressed) {
    b.rawPressed = raw;
    b.rawChangedAt = now;
  }
  if (raw != b.pressed && now - b.rawChangedAt >= DEBOUNCE_MS) {
    b.pressed = raw;
    if (raw) b.justPressed = true;
    else b.justReleased = true;
  }
}

// Sama KY-040 dekooder, mida kasutab Simon Says v1.
const int8_t ENCODER_TRANSITIONS[16] = {
   0, -1,  1,  0,
   1,  0,  0, -1,
  -1,  0,  0,  1,
   0,  1, -1,  0
};
byte previousEncoderState = 0;
int8_t encoderAccumulator = 0;
// Teise vajutuse ootel on yks vabastatud vajutus.
bool encoderClickPending = false;
unsigned long encoderFirstReleaseAt = 0;
// Kui topeltvajutus on teise nupu ALLAVAJUTUSE hetkel toodeldud,
// ei tohi selle vabastamine tekitada uut yksikvajutust.
bool encoderIgnoreNextRelease = false;

void updateButton(Button &b, unsigned long now) {
  updateButtonSample(b, now, digitalRead(b.pin) == LOW);
}

void sampleGameButtons(unsigned long now) {
#if defined(__AVR_ATmega328P__)
  // Uno D2-D5 on samas pordis: yks lugemine koigile mangijatele.
  byte snapshot = PIND;
  for (byte i = 0; i < COUNT; i++) {
    updateButtonSample(gameButtons[i], now, !(snapshot & (1 << BUTTON_PINS[i])));
  }
#else
  for (byte i = 0; i < COUNT; i++) updateButton(gameButtons[i], now);
#endif
}

// Retrohelid: vaike RAM-jada, ilma delay() ja ilma uute teekideta.
// Iga samm: sagedus (Hz), heli kestus (ms), sellele jargnev paus (ms).
struct SoundStep { uint16_t hz, duration, gap; };
const byte MAX_SOUND_STEPS = 6;
SoundStep soundSteps[MAX_SOUND_STEPS];
byte soundCount = 0;
byte soundIndex = 0;
unsigned long soundNextAt = 0;

enum SoundEffect {
  SFX_BOOT, SFX_MENU, SFX_CONFIRM, SFX_BACK, SFX_START,
  SFX_LEVEL, SFX_GAME_OVER, SFX_FALSE_START, SFX_WRONG,
  SFX_CORRECT, SFX_RECORD, SFX_SUMMARY, SFX_VICTORY, SFX_TIE
};
void playEffect(SoundEffect effect, byte color);

void lcdLine(byte row, const char* message) {
  lcd.setCursor(0, row);
  byte i = 0;
  while (i < LCD_COLS && message[i] != '\0') {
    lcd.print(message[i]);
    i++;
  }
  while (i++ < LCD_COLS) lcd.print(' ');
}

void allLedsOff() {
  for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], LOW);
}

void stopSounds() {
  soundCount = 0;
  soundIndex = 0;
  noTone(PIEZO_PIN);
}

void queueTone(uint16_t hz, uint16_t duration, uint16_t gap) {
  if (soundCount >= MAX_SOUND_STEPS) return;
  soundSteps[soundCount].hz = hz;
  soundSteps[soundCount].duration = duration;
  soundSteps[soundCount].gap = gap;
  soundCount++;
}

// Uus efekt asendab alati eelmise; jargmine toon ei blokeeri loop()-i.
void startSoundStep(unsigned long now) {
  if (soundIndex >= soundCount) {
    stopSounds();
    return;
  }
  const SoundStep &step = soundSteps[soundIndex++];
  tone(PIEZO_PIN, step.hz, step.duration);
  soundNextAt = now + step.duration + step.gap;
}

void updateSound(unsigned long now) {
  if (soundCount && (long)(now - soundNextAt) >= 0) {
    startSoundStep(now);
  }
}

// Simon: sama varv kasutab alati sama tooni. Kiire korgem algus
// annab 8-bitise efekti; kogu heli kestab sama kaua kui varem.
void playColorCue(byte color, unsigned int duration) {
  stopSounds();
  unsigned int attack = duration > 28 ? 28 : duration;
  queueTone(NOTE_HZ[color] * 2, attack, 0);
  if (duration > attack) queueTone(NOTE_HZ[color], duration - attack, 0);
  startSoundStep(millis());
}

// Muuda helide sagedusi ja kestusi siin. Koik jadad on originaalsed.
// color: nupu indeks 0..3 (vajalik ainult teatud efektidele).
void playEffect(SoundEffect effect, byte color) {
  stopSounds();
  unsigned int note = NOTE_HZ[color < COUNT ? color : 0];
  switch (effect) {
    case SFX_BOOT:
      queueTone(392, 75, 15); queueTone(523, 75, 15);
      queueTone(659, 75, 15); queueTone(784, 75, 15);
      queueTone(1047, 220, 0); break;
    case SFX_MENU:
      queueTone(1400, 18, 0); queueTone(850, 12, 0); break;
    case SFX_CONFIRM:
      queueTone(660, 35, 5); queueTone(1100, 50, 0); break;
    case SFX_BACK:
      queueTone(880, 40, 5); queueTone(440, 65, 0); break;
    case SFX_START:
      // Esimene toon kaivitub koos LED-iga, ei ole eelnevat meloodiat.
      queueTone(1450, 40, 0); queueTone(920, 65, 0); break;
    case SFX_LEVEL:
      queueTone(note, 65, 15); queueTone(784, 65, 15);
      queueTone(1175, 70, 15); queueTone(1568, 125, 0); break;
    case SFX_GAME_OVER:
      queueTone(784, 85, 10); queueTone(622, 85, 10);
      queueTone(466, 100, 10); queueTone(330, 120, 10);
      queueTone(220, 210, 0); break;
    case SFX_FALSE_START:
      queueTone(350, 85, 55); queueTone(220, 125, 0); break;
    case SFX_WRONG:
      queueTone(note, 55, 15); queueTone(850, 45, 0);
      queueTone(550, 45, 0); queueTone(350, 65, 0);
      queueTone(220, 140, 0); break;
    case SFX_CORRECT:
      queueTone(note, 70, 10); queueTone(1175, 100, 0); break;
    case SFX_RECORD:
      queueTone(note, 60, 10); queueTone(880, 70, 10);
      queueTone(1175, 70, 10); queueTone(1568, 180, 0); break;
    case SFX_SUMMARY:
      queueTone(523, 80, 10); queueTone(659, 80, 10);
      queueTone(784, 80, 10); queueTone(1047, 90, 10);
      queueTone(1319, 200, 0); break;
    case SFX_VICTORY:
      queueTone(note, 70, 15); queueTone(659, 80, 15);
      queueTone(988, 80, 15); queueTone(1319, 100, 15);
      queueTone(1568, 200, 0); break;
    case SFX_TIE:
      queueTone(660, 70, 25); queueTone(660, 70, 25);
      queueTone(990, 150, 0); break;
  }
  startSoundStep(millis());
}

// Rakenduse olek: korraga on aktiivne ainult yks menyy voi mang.
enum State {
  MENU_MAIN, MENU_REACTION, MENU_PLAYERS, MENU_DIFFICULTY,
  SIMON_SHOW_SEQUENCE, SIMON_PLAYER_INPUT, SIMON_ROUND_COMPLETE, SIMON_GAME_OVER,
  SOLO_WAIT_RELEASE, SOLO_WAIT_RANDOM, SOLO_WAIT_RESPONSE, SOLO_SHOW_RESULT, SOLO_SHOW_SUMMARY,
  MULTI_WAIT_RELEASE, MULTI_WAIT_RANDOM, MULTI_WAIT_RESPONSE, MULTI_SHOW_RESULT
};
enum Mode { MODE_SIMON, MODE_SOLO, MODE_MULTI };
void selectMode(Mode newMode);
State state = MENU_MAIN;
Mode mode = MODE_SIMON;
byte mainChoice = 0;
byte reactionChoice = 0;
byte playerCount = 4;
byte savedDifficulty[3] = {1, 1, 1};

// 2. SIMON SAYS V1
const byte MAX_SEQUENCE = 32;

// Raskusastmed vastavalt dokumentatsioonile: 7 s / 5 s / 3 s.
const unsigned long INPUT_LIMIT_MS[3] = {7000, 5000, 3000};
const unsigned int BASE_LIGHT_MS[3] = {650, 500, 350};
const unsigned int BETWEEN_LIGHTS_MS = 190;

byte simonSequence[MAX_SEQUENCE];
byte simonSequenceLength = 0;
byte simonInputIndex = 0;
byte simonShowIndex = 0;
bool simonLightIsOn = false;
unsigned long simonPhaseStartedAt = 0;
unsigned long simonLastInputAt = 0;
unsigned long simonRoundCompletedAt = 0;
unsigned long simonGameOverAt = 0;

void simonShowLevel(const char* phase) {
  char line[17];
  snprintf(line, sizeof(line), "Tase:%2u R:%c", (unsigned int)simonSequenceLength,
           DIFFICULTY_LETTERS[difficulty]);
  lcdLine(0, line);
  lcdLine(1, phase);
}

unsigned int simonLightDurationMs() {
  int duration = BASE_LIGHT_MS[difficulty] - (int)(simonSequenceLength - 1) * 12;
  if (duration < 180) duration = 180;
  return (unsigned int)duration;
}

void simonBeginRound(unsigned long now) {
  stopSounds();
  allLedsOff();
  if (simonSequenceLength >= MAX_SEQUENCE) {
    // Soovitud maksimaalne jada sai lopuni lahendatud.
    state = SIMON_GAME_OVER;
    simonGameOverAt = now;
    lcdLine(0, "KOIK TASEMED!");
    lcdLine(1, "OK=uuesti");
    playEffect(SFX_VICTORY, 0);
    return;
  }
  simonSequence[simonSequenceLength] = (byte)random(COUNT);
  simonSequenceLength++;
  simonShowIndex = 0;
  simonLightIsOn = false;
  simonPhaseStartedAt = now;
  state = SIMON_SHOW_SEQUENCE;
  simonShowLevel("Jata meelde...");
}

void simonStartGame(unsigned long now) {
  simonSequenceLength = 0;
  simonInputIndex = 0;
  simonBeginRound(now);
}

void simonStartPlayerInput(unsigned long now) {
  stopSounds();
  allLedsOff();
  state = SIMON_PLAYER_INPUT;
  simonInputIndex = 0;
  simonLastInputAt = now;
  simonShowLevel("Korda jada!");
}

void simonUpdateSequencePlayback(unsigned long now) {
  if (!simonLightIsOn) {
    if (now - simonPhaseStartedAt < BETWEEN_LIGHTS_MS) return;
    if (simonShowIndex >= simonSequenceLength) {
      simonStartPlayerInput(now);
      return;
    }
    byte led = simonSequence[simonShowIndex];
    digitalWrite(LED_PINS[led], HIGH);
    playColorCue(led, simonLightDurationMs());
    simonLightIsOn = true;
    simonPhaseStartedAt = now;
  } else if (now - simonPhaseStartedAt >= simonLightDurationMs()) {
    digitalWrite(LED_PINS[simonSequence[simonShowIndex]], LOW);
    stopSounds();
    simonShowIndex++;
    simonLightIsOn = false;
    simonPhaseStartedAt = now;
  }
}

void simonLoseGame(unsigned long now, const char* reason) {
  allLedsOff();
  state = SIMON_GAME_OVER;
  simonGameOverAt = now;
  lcdLine(0, reason);
  char line[17];
  // Punktid on edukalt labitud voorud, mitte ebaonnestunud vooru nr.
  snprintf(line, sizeof(line), "Tulemus: %u", (unsigned int)(simonSequenceLength - 1));
  lcdLine(1, line);
  playEffect(SFX_GAME_OVER, 0);
}

void simonUpdatePlayerInput(unsigned long now) {
  if (now - simonLastInputAt >= INPUT_LIMIT_MS[difficulty]) {
    simonLoseGame(now, "Aeg sai otsa!");
    return;
  }

  for (byte i = 0; i < COUNT; i++) {
    if (!gameButtons[i].justPressed) continue;

    playColorCue(i, 140);
    if (i != simonSequence[simonInputIndex]) {
      simonLoseGame(now, "Vale nupp!");
      return;
    }
    simonInputIndex++;
    simonLastInputAt = now;  // uus ajalimiit iga jargmise vajutuse jaoks

    if (simonInputIndex == simonSequenceLength) {
      state = SIMON_ROUND_COMPLETE;
      allLedsOff();
      simonRoundCompletedAt = now;
      lcdLine(0, "Tubli, oige jada!");
      char line[17];
      snprintf(line, sizeof(line), "Punkte: %u", (unsigned int)simonSequenceLength);
      lcdLine(1, line);
      playEffect(SFX_LEVEL, i);
    } else {
      char line[17];
      snprintf(line, sizeof(line), "Sisestus: %u/%u",
               (unsigned int)simonInputIndex, (unsigned int)simonSequenceLength);
      lcdLine(1, line);
    }
    return;
  }
}

void simonUpdateLedOutputs(unsigned long now) {
  if (state == SIMON_PLAYER_INPUT) {
    for (byte i = 0; i < COUNT; i++) {
      digitalWrite(LED_PINS[i], gameButtons[i].pressed ? HIGH : LOW);
    }
  } else if (state == SIMON_GAME_OVER) {
    // Kolm yhist vilgatust ebaonnestumise jarel.
    unsigned long t = now - simonGameOverAt;
    bool flashOn = (t < 900 && (t / 150) % 2 == 0);
    for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], flashOn ? HIGH : LOW);
  }
}

// 3. REACTION SOLO V2
const byte TOTAL_ATTEMPTS = 5;
const unsigned long RESULT_SHOW_MS = 2000;

byte soloTargetButton = 0;
unsigned long soloWaitUntil = 0;
unsigned long soloSignalAt = 0;
unsigned long soloResultAt = 0;
unsigned long soloBestReactionMs = 0; // kogu seansi rekord
bool soloHasRecord = false; // ka 0 ms on arvestatav tulemus
byte soloCompletedAttempts = 0;
unsigned long soloGameBestMs = 0;
uint64_t soloGameTotalMs = 0;

bool soloWasCorrect = false;

bool soloAllGameButtonsReleased() {
  for (byte i = 0; i < COUNT; i++) {
    // Ei alusta ooteaega enne, kui koik nupud on vabastatud.
    if (gameButtons[i].rawPressed || gameButtons[i].pressed) return false;
  }
  return true;
}

void soloStartWaiting() {
  state = SOLO_WAIT_RANDOM;
  soloTargetButton = (byte)random(COUNT);
  lcdLine(0, "LED = vajuta!");
  char line[17];
  snprintf(line, sizeof(line), "Katse %u/%u R:%c",
           (unsigned int)(soloCompletedAttempts + 1),
           (unsigned int)TOTAL_ATTEMPTS, DIFFICULTY_LETTERS[difficulty]);
  lcdLine(1, line);
  // Iga katse saab ERALDI juhusliku ooteaja, ka peale vahetulemust.
  soloWaitUntil = millis() + (unsigned long)random(
    (long)MIN_WAIT_MS[difficulty], (long)MAX_WAIT_MS[difficulty]);
}

void soloStartAttempt() {
  stopSounds();
  allLedsOff();
  soloWasCorrect = false;
  state = SOLO_WAIT_RELEASE;
  lcdLine(0, "REACTION SOLO");
  lcdLine(1, "Vabasta nupud!");
  if (soloAllGameButtonsReleased()) soloStartWaiting();
}

void soloStartGame() {
  // Uus mang nullib selle mangu statistika, aga mitte yldrekordit.
  soloCompletedAttempts = 0;
  soloGameBestMs = 0;
  soloGameTotalMs = 0;
  soloStartAttempt();
}

void soloShowSummary() {
  state = SOLO_SHOW_SUMMARY;
  allLedsOff();
  stopSounds();
  char line[17];
  unsigned long averageMs = (unsigned long)((soloGameTotalMs + TOTAL_ATTEMPTS / 2) / TOTAL_ATTEMPTS);
  snprintf(line, sizeof(line), "Parim: %lu ms", soloGameBestMs);
  lcdLine(0, line);
  if (averageMs <= 999) snprintf(line, sizeof(line), "Keskmine: %lu ms", averageMs);
  else snprintf(line, sizeof(line), "Keskm: %lu ms", averageMs);
  lcdLine(1, line);
  playEffect(SFX_SUMMARY, 0);
}

void soloFinishWithError(unsigned long now, const char* errorMessage) {
  state = SOLO_SHOW_RESULT;
  soloWasCorrect = false;
  soloResultAt = now;
  allLedsOff();
  stopSounds();
  lcdLine(0, errorMessage);
  lcdLine(1, "Katse kordub!");
  playEffect(SFX_FALSE_START, 0);
}

void soloStartSignal() {
  state = SOLO_WAIT_RESPONSE;
  allLedsOff();
  // Just LED on ametlik stardisignaal. Aja mootmine algab siin.
  digitalWrite(LED_PINS[soloTargetButton], HIGH);
  soloSignalAt = millis();
  playEffect(SFX_START, 0);
  // LCD jaab stardi ajal muutmata, et I2C ei viivitaks nupulugemist.
}

void soloFinishSuccess(byte pressedButton, unsigned long pressedAt,
                   unsigned long now) {
  unsigned long reactionMs = pressedAt - soloSignalAt;
  bool newRecord = (!soloHasRecord || reactionMs < soloBestReactionMs);
  if (newRecord) {
    soloBestReactionMs = reactionMs;
    soloHasRecord = true;
  }
  if (soloCompletedAttempts == 0 || reactionMs < soloGameBestMs) soloGameBestMs = reactionMs;
  soloGameTotalMs += reactionMs;
  soloCompletedAttempts++;

  state = SOLO_SHOW_RESULT;
  soloWasCorrect = true;
  soloResultAt = now;
  allLedsOff();
  stopSounds();

  char line[17];
  snprintf(line, sizeof(line), "Aeg: %lu ms", reactionMs);
  lcdLine(0, line);
  if (newRecord) {
    snprintf(line, sizeof(line), "%u/%u Uus rekord!",
             (unsigned int)soloCompletedAttempts, (unsigned int)TOTAL_ATTEMPTS);
    lcdLine(1, line);
  } else {
    snprintf(line, sizeof(line), "Katse %u/%u",
             (unsigned int)soloCompletedAttempts, (unsigned int)TOTAL_ATTEMPTS);
    lcdLine(1, line);
  }
  // Igal nupul on oma helikorgus ka Reaction Solo mangus.
  playEffect(newRecord ? SFX_RECORD : SFX_CORRECT, pressedButton);
}

void soloFinishWrongButton(byte pressedButton, unsigned long now) {
  state = SOLO_SHOW_RESULT;
  soloWasCorrect = false;
  soloResultAt = now;
  allLedsOff();
  stopSounds();
  lcdLine(0, "Vale nupp!");
  char line[17];
  snprintf(line, sizeof(line), "Oige:%u Kordub!", (unsigned int)soloTargetButton + 1);
  lcdLine(1, line);
  playEffect(SFX_WRONG, pressedButton);
}

void soloUpdateRandomWait(unsigned long now) {
  // Enne signaali ei tohi vajutada yhtegi mangunuppu.
  for (byte i = 0; i < COUNT; i++) {
    if (gameButtons[i].pressed || gameButtons[i].justPressed) {
      soloFinishWithError(now, "Liiga vara!");
      return;
    }
  }
  // Valestardi kontrollib ka kohe enne LED-i sytitamist.
  for (byte i = 0; i < COUNT; i++) {
    if (gameButtons[i].rawPressed) return; // oota debounce'i kinnitust
  }
  if ((long)(now - soloWaitUntil) >= 0) soloStartSignal();
}

void soloUpdateResponse(unsigned long now) {
  // Kui vajutati mitut nuppu, votame ajaliselt varaseima kinnitatud vajutuse.
  int8_t first = -1;
  unsigned long firstAt = 0;
  for (byte i = 0; i < COUNT; i++) {
    if (!gameButtons[i].justPressed) continue;
    unsigned long pressedAt = gameButtons[i].rawChangedAt;
    if (first < 0 || (long)(pressedAt - firstAt) < 0) {
      first = i;
      firstAt = pressedAt;
    }
  }
  if (first < 0) return;

  // Hiljem kinnitunud vajutus voib olla alanud enne stardisignaali.
  if ((long)(firstAt - soloSignalAt) < 0) {
    soloFinishWithError(now, "Liiga vara!");
  } else if ((byte)first != soloTargetButton) {
    soloFinishWrongButton((byte)first, now);
  } else {
    soloFinishSuccess((byte)first, firstAt, now);
  }
}

void soloUpdateResultLeds(unsigned long now) {
  if (state != SOLO_SHOW_RESULT) return;
  unsigned long elapsed = now - soloResultAt;
  if (elapsed >= 1000) {
    allLedsOff();
    return;
  }
  if (soloWasCorrect) {
    digitalWrite(LED_PINS[soloTargetButton], (elapsed / 160) % 2 == 0 ? HIGH : LOW);
  } else {
    bool on = (elapsed / 160) % 2 == 0;
    for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], on ? HIGH : LOW);
  }
}

// 4. REACTION MULTIPLAYER V1
unsigned long multiWaitUntil = 0;
unsigned long multiSignalAt = 0;
unsigned long multiResultAt = 0;
byte multiResultMask = 0; // bitid: milliste mangijate LED-id vilguvad

bool multiAllGameButtonsReleased() {
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].rawPressed || gameButtons[i].pressed) return false;
  }
  return true;
}

void multiStartWaiting() {
  state = MULTI_WAIT_RANDOM;
  lcdLine(0, "LED = vajuta!");
  char line[17];
  snprintf(line, sizeof(line), "M: %u Raskus: %c", (unsigned int)playerCount,
           DIFFICULTY_LETTERS[difficulty]);
  lcdLine(1, line);
  multiWaitUntil = millis() + (unsigned long)random(
      (long)MIN_WAIT_MS[difficulty], (long)MAX_WAIT_MS[difficulty]);
}

void multiStartGame() {
  stopSounds();
  allLedsOff();
  multiResultMask = 0;
  state = MULTI_WAIT_RELEASE;
  lcdLine(0, "REACTION MULTI");
  lcdLine(1, "Vabasta nupud!");
  if (multiAllGameButtonsReleased()) multiStartWaiting();
}

void multiFinishFalseStart(byte mask, unsigned long now) {
  state = MULTI_SHOW_RESULT;
  multiResultAt = now;
  multiResultMask = mask;
  allLedsOff();
  stopSounds();
  lcdLine(0, "Liiga vara!");
  char line[17] = "Valestart: ";
  byte pos = 11;
  for (byte i = 0; i < playerCount; i++) {
    if (mask & (1 << i)) line[pos++] = '1' + i;
  }
  line[pos] = '\0';
  lcdLine(1, line);
  playEffect(SFX_FALSE_START, 0);
}

void multiStartSignal() {
  state = MULTI_WAIT_RESPONSE;
  // LCD-d ei uuenda ajakriitilisel hetkel: I2C on aeglane.
  // Koik aktiivsed LED-id kaivitatakse samas loop-i iteratsioonis.
  for (byte i = 0; i < playerCount; i++) digitalWrite(LED_PINS[i], HIGH);
  multiSignalAt = millis();
  playEffect(SFX_START, 0);
}

void multiFinishSuccess(byte mask, unsigned long pressedAt, unsigned long now) {
  state = MULTI_SHOW_RESULT;
  multiResultAt = now;
  multiResultMask = mask;
  allLedsOff();
  stopSounds();
  char line[17];
  bool tie = (mask & (mask - 1)) != 0;
  byte winner = 0;
  if (tie) {
    char title[17] = "Viik: M";
    byte pos = 7;
    for (byte i = 0; i < playerCount; i++) {
      if (mask & (1 << i)) title[pos++] = '1' + i;
    }
    title[pos] = '\0';
    lcdLine(0, title);
  } else {
    while (!(mask & (1 << winner))) winner++;
    snprintf(line, sizeof(line), "Voitis: M%u", (unsigned int)winner + 1);
    lcdLine(0, line);
  }
  snprintf(line, sizeof(line), "Aeg: %lu ms", pressedAt - multiSignalAt);
  lcdLine(1, line);
  playEffect(tie ? SFX_TIE : SFX_VICTORY, winner);
}

void multiUpdateRandomWait(unsigned long now) {
  byte mask = 0;
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].pressed) mask |= 1 << i;
  }
  if (mask) { multiFinishFalseStart(mask, now); return; }
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].rawPressed) return;
  }
  if ((long)(now - multiWaitUntil) >= 0) multiStartSignal();
}

void multiUpdateResponse(unsigned long now) {
  byte mask = 0;
  unsigned long firstAt = 0;
  // Kasutame kinnitatud vajutuse algusaega, mitte 25 ms hilisemat kinnitamist.
  for (byte i = 0; i < playerCount; i++) {
    if (!gameButtons[i].justPressed) continue;
    unsigned long at = gameButtons[i].rawChangedAt;
    if (!mask || (long)(at - firstAt) < 0) {
      mask = 1 << i;
      firstAt = at;
    } else if (at == firstAt) {
      mask |= 1 << i;
    }
  }
  if (!mask) return;
  if ((long)(firstAt - multiSignalAt) < 0) multiFinishFalseStart(mask, now);
  else multiFinishSuccess(mask, firstAt, now);
}

void multiUpdateResultLeds(unsigned long now) {
  unsigned long elapsed = now - multiResultAt;
  bool on = elapsed < 1200 && (elapsed / 160) % 2 == 0;
  for (byte i = 0; i < COUNT; i++) {
    digitalWrite(LED_PINS[i], on && (multiResultMask & (1 << i)) ? HIGH : LOW);
  }
}

// 5. YHINE MENYY JA JUHTIMINE
void showMainMenu() {
  state = MENU_MAIN;
  lcdLine(0, "Vali mang:");
  lcdLine(1, mainChoice == 0 ? "> Simon Says" : "> Reaction Game");
}

void showReactionMenu() {
  state = MENU_REACTION;
  lcdLine(0, "REACTION GAME");
  lcdLine(1, reactionChoice == 0 ? "> Solo (5x)" : "> Multiplayer");
}

void showPlayersMenu() {
  state = MENU_PLAYERS;
  lcdLine(0, "REACTION MULTI");
  char line[17];
  snprintf(line, sizeof(line), "Mangijaid: %u", (unsigned int)playerCount);
  lcdLine(1, line);
}

void showDifficultyMenu() {
  state = MENU_DIFFICULTY;
  lcdLine(0, mode == MODE_SIMON ? "SIMON SAYS" :
             mode == MODE_SOLO ? "REACTION SOLO" : "REACTION MULTI");
  char line[17];
  snprintf(line, sizeof(line), "Raskus: %s", DIFFICULTY_NAMES[difficulty]);
  lcdLine(1, line);
}

void selectMode(Mode newMode) {
  mode = newMode;
  difficulty = savedDifficulty[(byte)mode];
  if (mode == MODE_MULTI) showPlayersMenu();
  else showDifficultyMenu();
}

void startSelectedGame() {
  stopSounds();
  allLedsOff();
  if (mode == MODE_SIMON) simonStartGame(millis());
  else if (mode == MODE_SOLO) soloStartGame();
  else multiStartGame();
}

bool isFinalResult() {
  return state == SIMON_GAME_OVER || state == SOLO_SHOW_SUMMARY ||
         state == MULTI_SHOW_RESULT;
}

void encoderTurn(int8_t direction) {
  if (state == MENU_MAIN) {
    mainChoice = 1 - mainChoice;
    showMainMenu();
  } else if (state == MENU_REACTION) {
    reactionChoice = 1 - reactionChoice;
    showReactionMenu();
  } else if (state == MENU_PLAYERS) {
    playerCount = 2 + (playerCount - 2 + (direction > 0 ? 1 : 2)) % 3;
    showPlayersMenu();
  } else if (state == MENU_DIFFICULTY) {
    difficulty = (difficulty + (direction > 0 ? 1 : 2)) % 3;
    savedDifficulty[(byte)mode] = difficulty;
    showDifficultyMenu();
  } else return;
  playEffect(SFX_MENU, 0);
}

void encoderShortPress(unsigned long) {
  if (state == MENU_MAIN) {
    if (mainChoice == 0) selectMode(MODE_SIMON);
    else showReactionMenu();
  } else if (state == MENU_REACTION) {
    selectMode(reactionChoice == 0 ? MODE_SOLO : MODE_MULTI);
  } else if (state == MENU_PLAYERS) {
    showDifficultyMenu();
  } else if (state == MENU_DIFFICULTY || isFinalResult()) {
    startSelectedGame();
  } else return;
  playEffect(SFX_CONFIRM, 0);
}

// Kaks kiiret vajutust on ALATI tagasikask, ka mangu keskel.
// Mangu ajal ei taaskaivitata mangu, vaid minnakse peamenyysse.
void encoderDoublePress(unsigned long) {
  if (state == MENU_MAIN) return;  // edasi tagasi minna pole voimalik
  stopSounds();
  allLedsOff();
  if (state == MENU_REACTION) showMainMenu();
  else if (state == MENU_PLAYERS) showReactionMenu();
  else if (state == MENU_DIFFICULTY) {
    if (mode == MODE_MULTI) showPlayersMenu();
    else if (mode == MODE_SOLO) showReactionMenu();
    else showMainMenu();
  } else {
    // Simon: jada kuvamine, sisestus, vootu tulemus, game over.
    // Solo: ooteaeg, stardisignaal, tulemus, kokkuvote.
    // Multi: ooteaeg, stardisignaal, tulemus.
    showMainMenu();
  }
  playEffect(SFX_BACK, 0);
}

void updateEncoderRotation() {
  byte newState = (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT);
  byte index = (previousEncoderState << 2) | newState;
  previousEncoderState = newState;
  encoderAccumulator += ENCODER_TRANSITIONS[index];
  if (encoderAccumulator >= 4) {
    encoderAccumulator = 0;
    encoderTurn(ENCODER_REVERSE_DIRECTION ? -1 : 1);
  } else if (encoderAccumulator <= -4) {
    encoderAccumulator = 0;
    encoderTurn(ENCODER_REVERSE_DIRECTION ? 1 : -1);
  }
}

void updateEncoderButton(unsigned long now) {
  // Yks vajutus kinnitatakse alles siis, kui teist vajutust ei tulnud.
  // Kui uus vajutus on alanud, oota kontaktiporke kinnitust ega
  // kaota topeltvajutust isegi 400 ms piiri lahedal.
  if (encoderClickPending && !encoderButton.rawPressed &&
      now - encoderFirstReleaseAt > DOUBLE_CLICK_MS) {
    encoderClickPending = false;
    encoderShortPress(now);
  }

  if (encoderButton.justPressed && encoderClickPending) {
    // rawChangedAt: teise vajutuse tegelik algus, mitte debounce'i lopp.
    unsigned long gap = encoderButton.rawChangedAt - encoderFirstReleaseAt;
    encoderClickPending = false;
    if (gap <= DOUBLE_CLICK_MS) {
      encoderIgnoreNextRelease = true;
      encoderDoublePress(now);
    } else {
      encoderShortPress(now);
    }
  }

  if (encoderButton.justReleased) {
    if (encoderIgnoreNextRelease) {
      encoderIgnoreNextRelease = false;
    } else {
      encoderClickPending = true;
      encoderFirstReleaseAt = now;
    }
  }
}

void setup() {
  unsigned long now = millis();
  for (byte i = 0; i < COUNT; i++) {
    initButton(gameButtons[i], BUTTON_PINS[i], now);
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }
  pinMode(PIEZO_PIN, OUTPUT);
  initButton(encoderButton, ENC_SW, now);
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT, INPUT_PULLUP);
  previousEncoderState = (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  randomSeed(analogRead(A0)); // A0 vaba, sama mis Simon Says v1-s
  // Kui encoder on kaivitamisel all, ignoreerime selle esimest vabastust.
  encoderIgnoreNextRelease = encoderButton.pressed;
  showMainMenu();
  playEffect(SFX_BOOT, 0);
}

void loop() {
  unsigned long now = millis();
  sampleGameButtons(now);
  updateButton(encoderButton, now);
  updateEncoderRotation();
  State beforeEncoder = state;
  updateEncoderButton(now);
  // Menyyu vahetamisel ei kasuta eelmise oleku nupusyndmusi.
  if (state != beforeEncoder) return;
  now = millis();

  switch (state) {
    case MENU_MAIN: case MENU_REACTION: case MENU_PLAYERS: case MENU_DIFFICULTY:
      break;
    case SIMON_SHOW_SEQUENCE: simonUpdateSequencePlayback(now); break;
    case SIMON_PLAYER_INPUT: simonUpdatePlayerInput(now); break;
    case SIMON_ROUND_COMPLETE:
      if (now - simonRoundCompletedAt >= 750) simonBeginRound(now);
      break;
    case SIMON_GAME_OVER: break;
    case SOLO_WAIT_RELEASE:
      if (soloAllGameButtonsReleased()) soloStartWaiting();
      break;
    case SOLO_WAIT_RANDOM: soloUpdateRandomWait(now); break;
    case SOLO_WAIT_RESPONSE: soloUpdateResponse(now); break;
    case SOLO_SHOW_RESULT:
      soloUpdateResultLeds(now);
      if (now - soloResultAt >= RESULT_SHOW_MS) {
        if (soloCompletedAttempts == TOTAL_ATTEMPTS) soloShowSummary();
        else soloStartAttempt();
      }
      break;
    case SOLO_SHOW_SUMMARY: break;
    case MULTI_WAIT_RELEASE:
      if (multiAllGameButtonsReleased()) multiStartWaiting();
      break;
    case MULTI_WAIT_RANDOM: multiUpdateRandomWait(now); break;
    case MULTI_WAIT_RESPONSE: multiUpdateResponse(now); break;
    case MULTI_SHOW_RESULT: multiUpdateResultLeds(now); break;
  }
  now = millis();
  simonUpdateLedOutputs(now);
  updateSound(now);
}

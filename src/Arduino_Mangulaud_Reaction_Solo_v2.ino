/*
  Arduino Mangulaud - 2. etapp: Reaction Solo v2

  Sama Wokwi skeem ja samad Arduino Uno R3 viigud nagu Simon Says v1:
    4 mangunuppu: D2, D3, D4, D5 -> GND (INPUT_PULLUP)
    4 LED-i:     D6, D7, D8, D9 -> sobiv takisti -> LED -> GND
    Piezo:       D10 -> GND
    KY-040 CLK:  D11, DT: D12, SW: A1, +: 5V, GND: GND
    LCD 16x2:    SDA: A4, SCL: A5, VCC: 5V, GND: GND (I2C: 0x27)

  Teek: LiquidCrystal_I2C (toetab lcd.init() ja lcd.backlight()).
  NB! LED-iga arcade-nuppude tegelik toide ja voolupiiramine
       tuleb hiljem vastavalt nende mudelile eraldi kontrollida.

  Juhtimine:
    KY-040 pooramine menyyus: muuda raskusastet
    KY-040 lyhike vajutus menyyus: alusta mangu
    KY-040 pikk vajutus mangu ajal (2 s): alusta sama raskusega uuesti
    KY-040 lyhike vajutus lopuekraanil: uus viie katsega mang
    KY-040 pikk vajutus lopuekraanil: raskusastme valik

  Mang:
    1. Puhka nupud lahti; siis algab juhuslik ooteaeg.
    2. Enneaegne vajutus on valestart.
    3. Yks juhuslik LED syttib ja kolab stardisignaal.
    4. Vajuta just selle LED-i nuppu. Vale nupp = viga.
    5. LCD kuvab iga katse aja 2 sekundiks; uus katse algab ise.
    6. Vale nupp / valestart: sama katse kordub, aeg ei lahe arvesse.
    7. Viie eduka katse lopus: parim ja keskmine aeg (umardatud ms).
    8. Yldrekord sailib RAM-is seni, kuni Arduino on sisse lylitatud.

  LCD tekstid on ASCII-s, sest 16x2 LCD ei pruugi eesti tahti kuvada.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>
#include <stdint.h>

const byte COUNT = 4;
const byte BUTTON_PINS[COUNT] = {2, 3, 4, 5};
const byte LED_PINS[COUNT] = {6, 7, 8, 9};
const unsigned int NOTE_HZ[COUNT] = {262, 330, 392, 523};

const byte PIEZO_PIN = 10;
const byte ENC_CLK = 11;
const byte ENC_DT = 12;
const byte ENC_SW = A1;

LiquidCrystal_I2C lcd(0x27, 16, 2);

const unsigned long DEBOUNCE_MS = 25;
const unsigned long LONG_PRESS_MS = 2000;
const byte TOTAL_ATTEMPTS = 5;
const unsigned long RESULT_SHOW_MS = 2000;

// Need vahemikud valisime esialgseks teostuseks; dokument ei maaratle
// reaktsioonimangu kolme raskusastme tapselt arvulisi vahemikke.
// Valime juhusliku ooteaja [MIN_WAIT_MS, MAX_WAIT_MS) piires.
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

void initButton(Button &b, byte pin, unsigned long now) {
  b.pin = pin;
  pinMode(pin, INPUT_PULLUP);
  b.rawPressed = (digitalRead(pin) == LOW);
  b.pressed = b.rawPressed;
  b.justPressed = false;
  b.justReleased = false;
  b.rawChangedAt = now;
}

void updateButton(Button &b, unsigned long now) {
  b.justPressed = false;
  b.justReleased = false;
  bool raw = (digitalRead(b.pin) == LOW);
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
unsigned long encoderPressedAt = 0;
bool encoderLongHandled = false;

enum State {
  CHOOSE_DIFFICULTY,
  WAIT_RELEASE,
  WAIT_RANDOM,
  WAIT_RESPONSE,
  SHOW_RESULT,
  SHOW_SUMMARY
};
State state = CHOOSE_DIFFICULTY;

byte targetButton = 0;
unsigned long waitUntil = 0;
unsigned long signalAt = 0;
unsigned long resultAt = 0;
unsigned long bestReactionMs = 0; // kogu seansi rekord
bool hasRecord = false; // ka 0 ms on arvestatav tulemus
byte completedAttempts = 0;
unsigned long gameBestMs = 0;
uint64_t gameTotalMs = 0;

// Kaheastmeline heli: esmalt nupu enda toon, siis voit/vea signaal.
bool nextTonePending = false;
unsigned long nextToneAt = 0;
unsigned int nextToneHz = 0;
unsigned int nextToneLengthMs = 0;

bool wasCorrect = false;

void lcdLine(byte row, const char* message) {
  lcd.setCursor(0, row);
  byte i = 0;
  while (i < 16 && message[i] != '\0') {
    lcd.print(message[i]);
    i++;
  }
  while (i++ < 16) lcd.print(' ');
}

void allLedsOff() {
  for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], LOW);
}

void stopSounds() {
  nextTonePending = false;
  noTone(PIEZO_PIN);
}

void scheduleFollowupTone(unsigned long now, unsigned int hz,
                          unsigned int lengthMs) {
  nextTonePending = true;
  nextToneAt = now + 150;
  nextToneHz = hz;
  nextToneLengthMs = lengthMs;
}

void updateSound(unsigned long now) {
  if (nextTonePending && (long)(now - nextToneAt) >= 0) {
    nextTonePending = false;
    tone(PIEZO_PIN, nextToneHz, nextToneLengthMs);
  }
}

void showDifficulty() {
  lcdLine(0, "REACTION SOLO");
  char line[17];
  snprintf(line, sizeof(line), "Raskus: %s", DIFFICULTY_NAMES[difficulty]);
  lcdLine(1, line);
}

bool allGameButtonsReleased() {
  for (byte i = 0; i < COUNT; i++) {
    // Ei alusta ooteaega enne, kui koik nupud on vabastatud.
    if (gameButtons[i].rawPressed || gameButtons[i].pressed) return false;
  }
  return true;
}

void startWaiting() {
  state = WAIT_RANDOM;
  targetButton = (byte)random(COUNT);
  lcdLine(0, "Valmis... OOTA!");
  char line[17];
  snprintf(line, sizeof(line), "Katse %u/%u R:%c",
           (unsigned int)(completedAttempts + 1),
           (unsigned int)TOTAL_ATTEMPTS, DIFFICULTY_LETTERS[difficulty]);
  lcdLine(1, line);
  // Iga katse saab ERALDI juhusliku ooteaja, ka peale vahetulemust.
  waitUntil = millis() + (unsigned long)random(
    (long)MIN_WAIT_MS[difficulty], (long)MAX_WAIT_MS[difficulty]);
}

void startAttempt() {
  stopSounds();
  allLedsOff();
  wasCorrect = false;
  state = WAIT_RELEASE;
  lcdLine(0, "REACTION SOLO");
  lcdLine(1, "Vabasta nupud!");
  if (allGameButtonsReleased()) startWaiting();
}

void startGame() {
  // Uus mang nullib selle mangu statistika, aga mitte yldrekordit.
  completedAttempts = 0;
  gameBestMs = 0;
  gameTotalMs = 0;
  startAttempt();
}

void showSummary() {
  state = SHOW_SUMMARY;
  allLedsOff();
  stopSounds();
  tone(PIEZO_PIN, 1047, 350);
  char line[17];
  unsigned long averageMs = (unsigned long)((gameTotalMs + TOTAL_ATTEMPTS / 2) / TOTAL_ATTEMPTS);
  snprintf(line, sizeof(line), "Parim: %lu ms", gameBestMs);
  lcdLine(0, line);
  if (averageMs <= 999) snprintf(line, sizeof(line), "Keskmine: %lu ms", averageMs);
  else snprintf(line, sizeof(line), "Keskm: %lu ms", averageMs);
  lcdLine(1, line);
}

void finishWithError(unsigned long now, const char* errorMessage) {
  state = SHOW_RESULT;
  wasCorrect = false;
  resultAt = now;
  allLedsOff();
  stopSounds();
  tone(PIEZO_PIN, 180, 380);
  lcdLine(0, errorMessage);
  lcdLine(1, "Katse kordub!");
}

void startSignal() {
  state = WAIT_RESPONSE;
  allLedsOff();
  // Just LED on ametlik stardisignaal. Aja mootmine algab siin.
  digitalWrite(LED_PINS[targetButton], HIGH);
  signalAt = millis();
  tone(PIEZO_PIN, 880, 110);
  lcdLine(0, "VAJUTA!");
  char line[17];
  snprintf(line, sizeof(line), "Katse %u/%u R:%c",
           (unsigned int)(completedAttempts + 1),
           (unsigned int)TOTAL_ATTEMPTS, DIFFICULTY_LETTERS[difficulty]);
  lcdLine(1, line);
}

void finishSuccess(byte pressedButton, unsigned long pressedAt,
                   unsigned long now) {
  unsigned long reactionMs = pressedAt - signalAt;
  bool newRecord = (!hasRecord || reactionMs < bestReactionMs);
  if (newRecord) {
    bestReactionMs = reactionMs;
    hasRecord = true;
  }
  if (completedAttempts == 0 || reactionMs < gameBestMs) gameBestMs = reactionMs;
  gameTotalMs += reactionMs;
  completedAttempts++;

  state = SHOW_RESULT;
  wasCorrect = true;
  resultAt = now;
  allLedsOff();
  stopSounds();
  // Igal nupul on oma helikorgus ka Reaction Solo mangus.
  tone(PIEZO_PIN, NOTE_HZ[pressedButton], 110);
  scheduleFollowupTone(now, newRecord ? 1047 : 784, 220);

  char line[17];
  snprintf(line, sizeof(line), "Aeg: %lu ms", reactionMs);
  lcdLine(0, line);
  if (newRecord) {
    snprintf(line, sizeof(line), "%u/%u Uus rekord!",
             (unsigned int)completedAttempts, (unsigned int)TOTAL_ATTEMPTS);
    lcdLine(1, line);
  } else {
    snprintf(line, sizeof(line), "Katse %u/%u",
             (unsigned int)completedAttempts, (unsigned int)TOTAL_ATTEMPTS);
    lcdLine(1, line);
  }
}

void finishWrongButton(byte pressedButton, unsigned long now) {
  state = SHOW_RESULT;
  wasCorrect = false;
  resultAt = now;
  allLedsOff();
  stopSounds();
  tone(PIEZO_PIN, NOTE_HZ[pressedButton], 110);
  scheduleFollowupTone(now, 180, 380);
  lcdLine(0, "Vale nupp!");
  char line[17];
  snprintf(line, sizeof(line), "Oige:%u Kordub!", (unsigned int)targetButton + 1);
  lcdLine(1, line);
}

void updateRandomWait(unsigned long now) {
  // Enne signaali ei tohi vajutada yhtegi mangunuppu.
  for (byte i = 0; i < COUNT; i++) {
    if (gameButtons[i].pressed || gameButtons[i].justPressed) {
      finishWithError(now, "Liiga vara!");
      return;
    }
  }
  // Valestardi kontrollib ka kohe enne LED-i sytitamist.
  for (byte i = 0; i < COUNT; i++) {
    if (gameButtons[i].rawPressed) return; // oota debounce'i kinnitust
  }
  if ((long)(now - waitUntil) >= 0) startSignal();
}

void updateResponse(unsigned long now) {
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
  if ((long)(firstAt - signalAt) < 0) {
    finishWithError(now, "Liiga vara!");
  } else if ((byte)first != targetButton) {
    finishWrongButton((byte)first, now);
  } else {
    finishSuccess((byte)first, firstAt, now);
  }
}

void updateResultLeds(unsigned long now) {
  if (state != SHOW_RESULT) return;
  unsigned long elapsed = now - resultAt;
  if (elapsed >= 1000) {
    allLedsOff();
    return;
  }
  if (wasCorrect) {
    digitalWrite(LED_PINS[targetButton], (elapsed / 160) % 2 == 0 ? HIGH : LOW);
  } else {
    bool on = (elapsed / 160) % 2 == 0;
    for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], on ? HIGH : LOW);
  }
}

void encoderTurn(int8_t direction) {
  if (state != CHOOSE_DIFFICULTY) return;
  // Kui Wokwis liigub valik valepidi, vaheta +1 ja +2.
  difficulty = (byte)((difficulty + (direction > 0 ? 1 : 2)) % 3);
  showDifficulty();
  tone(PIEZO_PIN, 900, 30);
}

void updateEncoderRotation() {
  byte newState = (digitalRead(ENC_CLK) << 1) | digitalRead(ENC_DT);
  byte index = (previousEncoderState << 2) | newState;
  previousEncoderState = newState;
  encoderAccumulator += ENCODER_TRANSITIONS[index];
  if (encoderAccumulator >= 4) {
    encoderAccumulator = 0;
    encoderTurn(1);
  } else if (encoderAccumulator <= -4) {
    encoderAccumulator = 0;
    encoderTurn(-1);
  }
}

void encoderShortPress(unsigned long now) {
  if (state == CHOOSE_DIFFICULTY || state == SHOW_SUMMARY) {
    startGame();
  }
}

void encoderLongPress(unsigned long now) {
  if (state == SHOW_SUMMARY) {
    allLedsOff();
    stopSounds();
    state = CHOOSE_DIFFICULTY;
    showDifficulty();
  } else if (state != CHOOSE_DIFFICULTY) {
    startGame(); // mangu ajal pikk vajutus = uus viie katsega mang
  }
}

void updateEncoderButton(unsigned long now) {
  if (encoderButton.justPressed) {
    encoderPressedAt = now;
    encoderLongHandled = false;
  }
  if (encoderButton.pressed && !encoderLongHandled &&
      now - encoderPressedAt >= LONG_PRESS_MS) {
    encoderLongHandled = true;
    encoderLongPress(now);
  }
  if (encoderButton.justReleased && !encoderLongHandled) {
    encoderShortPress(now);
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
  showDifficulty();
}

void loop() {
  unsigned long now = millis();

  for (byte i = 0; i < COUNT; i++) updateButton(gameButtons[i], now);
  updateButton(encoderButton, now);
  updateEncoderRotation();
  updateEncoderButton(now);

  switch (state) {
    case CHOOSE_DIFFICULTY:
      break;
    case WAIT_RELEASE:
      if (allGameButtonsReleased()) startWaiting();
      break;
    case WAIT_RANDOM:
      updateRandomWait(now);
      break;
    case WAIT_RESPONSE:
      updateResponse(now);
      break;
    case SHOW_RESULT:
      updateResultLeds(now);
      if (now - resultAt >= RESULT_SHOW_MS) {
        if (completedAttempts == TOTAL_ATTEMPTS) showSummary();
        else startAttempt();
      }
      break;
    case SHOW_SUMMARY:
      break;
  }

  updateSound(now);
}

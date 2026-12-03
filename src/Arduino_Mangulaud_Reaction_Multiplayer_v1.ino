/* Arduino Mangulaud - Reaction Multiplayer v1
   Sama viigujaotus ning LiquidCrystal_I2C teek nagu Reaction Solo v1.
   2-4 mangijat: kasutatakse nuppe 1..N (D2..D5), ylejaanud on passiivsed.
   Vali mangijate arv ja raskus, lyhike vajutus kinnitab.
   Lopuekraan: lyhike = uus voor, pikk (2 s) = raskus; sealt pikk = mangijate arv.
   Mangu ajal pikk vajutus taaskaivitab vooru.
   Yks voor korraga, valestart katkestab vooru, sama ms = viik.
   Aeg algab LED-ide syttimisel. LCD ja heli ei maaratle stardiaega.
   25 ms debounce, kuid reaktsiooniaeg loetakse vajutuse algusest.
   ASCII tekstid LCD jaoks. */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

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
unsigned long encoderPressedAt = 0;
bool encoderLongHandled = false;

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

enum State {
  CHOOSE_PLAYERS, CHOOSE_DIFFICULTY, WAIT_RELEASE,
  WAIT_RANDOM, WAIT_RESPONSE, SHOW_RESULT
};
State state = CHOOSE_PLAYERS;
byte playerCount = 4;
unsigned long waitUntil = 0;
unsigned long signalAt = 0;
unsigned long resultAt = 0;
byte resultMask = 0; // bitid: milliste mangijate LED-id vilguvad

bool nextTonePending = false;
unsigned long nextToneAt = 0;
unsigned int nextToneHz = 0;
unsigned int nextToneLengthMs = 0;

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

void showPlayers() {
  lcdLine(0, "REACTION MULTI");
  char line[17];
  snprintf(line, sizeof(line), "Mangijaid: %u", (unsigned int)playerCount);
  lcdLine(1, line);
}

void showDifficulty() {
  lcdLine(0, "REACTION MULTI");
  char line[17];
  snprintf(line, sizeof(line), "Raskus: %s", DIFFICULTY_NAMES[difficulty]);
  lcdLine(1, line);
}

bool allGameButtonsReleased() {
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].rawPressed || gameButtons[i].pressed) return false;
  }
  return true;
}

void startWaiting() {
  state = WAIT_RANDOM;
  lcdLine(0, "LED = vajuta!");
  char line[17];
  snprintf(line, sizeof(line), "M: %u Raskus: %c", (unsigned int)playerCount,
           DIFFICULTY_LETTERS[difficulty]);
  lcdLine(1, line);
  waitUntil = millis() + (unsigned long)random(
      (long)MIN_WAIT_MS[difficulty], (long)MAX_WAIT_MS[difficulty]);
}

void startGame() {
  stopSounds();
  allLedsOff();
  resultMask = 0;
  state = WAIT_RELEASE;
  lcdLine(0, "REACTION MULTI");
  lcdLine(1, "Vabasta nupud!");
  if (allGameButtonsReleased()) startWaiting();
}

void finishFalseStart(byte mask, unsigned long now) {
  state = SHOW_RESULT;
  resultAt = now;
  resultMask = mask;
  allLedsOff();
  stopSounds();
  tone(PIEZO_PIN, 180, 380);
  lcdLine(0, "Liiga vara!");
  char line[17] = "Valestart: ";
  byte pos = 11;
  for (byte i = 0; i < playerCount; i++) {
    if (mask & (1 << i)) line[pos++] = '1' + i;
  }
  line[pos] = '\0';
  lcdLine(1, line);
}

void startSignal() {
  state = WAIT_RESPONSE;
  // LCD-d ei uuenda ajakriitilisel hetkel: I2C on aeglane.
  // Koik aktiivsed LED-id kaivitatakse samas loop-i iteratsioonis.
  for (byte i = 0; i < playerCount; i++) digitalWrite(LED_PINS[i], HIGH);
  signalAt = millis();
  tone(PIEZO_PIN, 880, 110);
}

void finishSuccess(byte mask, unsigned long pressedAt, unsigned long now) {
  state = SHOW_RESULT;
  resultAt = now;
  resultMask = mask;
  allLedsOff();
  stopSounds();
  char line[17];
  bool tie = (mask & (mask - 1)) != 0;
  if (tie) {
    char title[17] = "Viik: M";
    byte pos = 7;
    for (byte i = 0; i < playerCount; i++) {
      if (mask & (1 << i)) title[pos++] = '1' + i;
    }
    title[pos] = '\0';
    lcdLine(0, title);
    tone(PIEZO_PIN, 660, 180);
  } else {
    byte winner = 0;
    while (!(mask & (1 << winner))) winner++;
    snprintf(line, sizeof(line), "Voitis: M%u", (unsigned int)winner + 1);
    lcdLine(0, line);
    tone(PIEZO_PIN, NOTE_HZ[winner], 110);
    scheduleFollowupTone(now, 1047, 220);
  }
  snprintf(line, sizeof(line), "Aeg: %lu ms", pressedAt - signalAt);
  lcdLine(1, line);
}

void updateRandomWait(unsigned long now) {
  byte mask = 0;
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].pressed) mask |= 1 << i;
  }
  if (mask) { finishFalseStart(mask, now); return; }
  for (byte i = 0; i < playerCount; i++) {
    if (gameButtons[i].rawPressed) return;
  }
  if ((long)(now - waitUntil) >= 0) startSignal();
}

void updateResponse(unsigned long now) {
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
  if ((long)(firstAt - signalAt) < 0) finishFalseStart(mask, now);
  else finishSuccess(mask, firstAt, now);
}

void updateResultLeds(unsigned long now) {
  unsigned long elapsed = now - resultAt;
  bool on = elapsed < 1200 && (elapsed / 160) % 2 == 0;
  for (byte i = 0; i < COUNT; i++) {
    digitalWrite(LED_PINS[i], on && (resultMask & (1 << i)) ? HIGH : LOW);
  }
}

void encoderTurn(int8_t direction) {
  if (state == CHOOSE_PLAYERS) {
    playerCount = 2 + (playerCount - 2 + (direction > 0 ? 1 : 2)) % 3;
    showPlayers();
  } else if (state == CHOOSE_DIFFICULTY) {
    difficulty = (difficulty + (direction > 0 ? 1 : 2)) % 3;
    showDifficulty();
  } else return;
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

void encoderShortPress(unsigned long) {
  if (state == CHOOSE_PLAYERS) {
    state = CHOOSE_DIFFICULTY;
    showDifficulty();
  } else if (state == CHOOSE_DIFFICULTY || state == SHOW_RESULT) {
    startGame();
  }
}

void encoderLongPress(unsigned long) {
  if (state == CHOOSE_DIFFICULTY) {
    state = CHOOSE_PLAYERS;
    showPlayers();
  } else if (state == SHOW_RESULT) {
    allLedsOff();
    stopSounds();
    state = CHOOSE_DIFFICULTY;
    showDifficulty();
  } else if (state != CHOOSE_PLAYERS) {
    startGame();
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
  showPlayers();
}

void loop() {
  unsigned long now = millis();
  sampleGameButtons(now);
  updateButton(encoderButton, now);
  updateEncoderRotation();
  updateEncoderButton(now);
  now = millis();

  switch (state) {
    case CHOOSE_PLAYERS:
    case CHOOSE_DIFFICULTY: break;
    case WAIT_RELEASE:
      if (allGameButtonsReleased()) startWaiting();
      break;
    case WAIT_RANDOM: updateRandomWait(now); break;
    case WAIT_RESPONSE: updateResponse(now); break;
    case SHOW_RESULT: updateResultLeds(now); break;
  }
  updateSound(now);
}

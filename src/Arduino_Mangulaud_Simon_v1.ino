/*
  Arduino Mangulaud - 1. etapp: Simon Says (iseseisvalt mangitav versioon)

  Riistvara: Arduino Uno R3, 4 LED-iga nuppu, passiivne piezo,
  16x2 I2C LCD ja KY-040 poordkooder.

  Yhendused vastavalt projekti dokumentatsioonile:
    Nupud:       D2, D3, D4, D5 -> nupu teine kontakt GND
    LED-id:      D6, D7, D8, D9 -> SOBIV voolupiiramine -> LED -> GND
    Piezo:       D10 (+), GND (-)
    KY-040 CLK:  D11
    KY-040 DT:   D12
    KY-040 SW:   A1 (nupp GND suunas)
    KY-040 +:    5V (kui moodul on 5 V jaoks ette nahtud)
    KY-040 GND:  GND
    LCD SDA:     A4; LCD SCL: A5; LCD VCC: 5V; LCD GND: GND

  NB! LED-iga arcade-nuppude puhul kontrolli enne pinget, voolu
  ja seda, kas nuppu on juba integreeritud voolupiirav takisti.

  Arduino IDE teek: LiquidCrystal_I2C (lcd.init(), lcd.backlight()).
  LCD aadress on tihti 0x27, kuid voib olla ka 0x3F.

  Juhtimine:
    KY-040 pooramine: vali raskusaste.
    KY-040 lyhike vajutus: alusta / alusta sama raskusega uuesti.
    KY-040 pikk vajutus (2 s) mangu ajal: alusta sama mangu uuesti.
    KY-040 pikk vajutus tulemusekraanil: tagasi raskusastme valikusse.

  LCD kirjutised on ASCII kujul, sest tavalisel 16x2 LCD-l ei pruugi
  eesti tahed korrektselt kuvada.
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <stdio.h>

const byte COUNT = 4;
const byte BUTTON_PINS[COUNT] = {2, 3, 4, 5};
const byte LED_PINS[COUNT]    = {6, 7, 8, 9};
const unsigned int NOTE_HZ[COUNT] = {262, 330, 392, 523};

const byte PIEZO_PIN = 10;
const byte ENC_CLK = 11;
const byte ENC_DT  = 12;
const byte ENC_SW  = A1;

LiquidCrystal_I2C lcd(0x27, 16, 2);

const unsigned long DEBOUNCE_MS = 25;
const unsigned long LONG_PRESS_MS = 2000;
const byte MAX_SEQUENCE = 32;

// Raskusastmed vastavalt dokumentatsioonile: 7 s / 5 s / 3 s.
const unsigned long INPUT_LIMIT_MS[3] = {7000, 5000, 3000};
const unsigned int BASE_LIGHT_MS[3] = {650, 500, 350};
const unsigned int BETWEEN_LIGHTS_MS = 190;

const char* DIFFICULTY_NAMES[3] = {"Lihtne", "Keskmine", "Raske"};
const char DIFFICULTY_LETTERS[3] = {'L', 'K', 'R'};
byte difficulty = 1;  // alustame keskmise raskusega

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

// Loeme KY-040 neljaastmelisi kvadratuuri yleminekuid.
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
  SHOW_SEQUENCE,
  PLAYER_INPUT,
  ROUND_COMPLETE,
  GAME_OVER
};
State state = CHOOSE_DIFFICULTY;

byte sequence[MAX_SEQUENCE];
byte sequenceLength = 0;
byte inputIndex = 0;
byte showIndex = 0;
bool lightIsOn = false;
unsigned long phaseStartedAt = 0;
unsigned long lastInputAt = 0;
unsigned long roundCompletedAt = 0;
unsigned long gameOverAt = 0;

void lcdLine(byte row, const char* message) {
  lcd.setCursor(0, row);
  for (byte i = 0; i < 16; i++) {
    if (message[i] == '\0') {
      while (i++ < 16) lcd.print(' ');
      break;
    }
    lcd.print(message[i]);
  }
}

void allLedsOff() {
  for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], LOW);
}

void showDifficulty() {
  lcdLine(0, "SIMON SAYS");
  char line[17];
  snprintf(line, sizeof(line), "Raskus: %s", DIFFICULTY_NAMES[difficulty]);
  lcdLine(1, line);
}

void showLevel(const char* phase) {
  char line[17];
  snprintf(line, sizeof(line), "Tase:%2u R:%c", (unsigned int)sequenceLength,
           DIFFICULTY_LETTERS[difficulty]);
  lcdLine(0, line);
  lcdLine(1, phase);
}

unsigned int lightDurationMs() {
  int duration = BASE_LIGHT_MS[difficulty] - (int)(sequenceLength - 1) * 12;
  if (duration < 180) duration = 180;
  return (unsigned int)duration;
}

void beginRound(unsigned long now) {
  noTone(PIEZO_PIN);
  allLedsOff();
  if (sequenceLength >= MAX_SEQUENCE) {
    // Soovitud maksimaalne jada sai lopuni lahendatud.
    state = GAME_OVER;
    gameOverAt = now;
    lcdLine(0, "KOIK TASMED!");
    lcdLine(1, "OK=uuesti");
    tone(PIEZO_PIN, 880, 280);
    return;
  }
  sequence[sequenceLength] = (byte)random(COUNT);
  sequenceLength++;
  showIndex = 0;
  lightIsOn = false;
  phaseStartedAt = now;
  state = SHOW_SEQUENCE;
  showLevel("Jata meelde...");
}

void startGame(unsigned long now) {
  sequenceLength = 0;
  inputIndex = 0;
  beginRound(now);
}

void startPlayerInput(unsigned long now) {
  noTone(PIEZO_PIN);
  allLedsOff();
  state = PLAYER_INPUT;
  inputIndex = 0;
  lastInputAt = now;
  showLevel("Korda jada!");
}

void updateSequencePlayback(unsigned long now) {
  if (!lightIsOn) {
    if (now - phaseStartedAt < BETWEEN_LIGHTS_MS) return;
    if (showIndex >= sequenceLength) {
      startPlayerInput(now);
      return;
    }
    byte led = sequence[showIndex];
    digitalWrite(LED_PINS[led], HIGH);
    tone(PIEZO_PIN, NOTE_HZ[led]);
    lightIsOn = true;
    phaseStartedAt = now;
  } else if (now - phaseStartedAt >= lightDurationMs()) {
    digitalWrite(LED_PINS[sequence[showIndex]], LOW);
    noTone(PIEZO_PIN);
    showIndex++;
    lightIsOn = false;
    phaseStartedAt = now;
  }
}

void loseGame(unsigned long now, const char* reason) {
  allLedsOff();
  state = GAME_OVER;
  gameOverAt = now;
  tone(PIEZO_PIN, 175, 450);
  lcdLine(0, reason);
  char line[17];
  // Punktid on edukalt labitud voorud, mitte ebaonnestunud vooru nr.
  snprintf(line, sizeof(line), "Tulemus: %u", (unsigned int)(sequenceLength - 1));
  lcdLine(1, line);
}

void updatePlayerInput(unsigned long now) {
  if (now - lastInputAt >= INPUT_LIMIT_MS[difficulty]) {
    loseGame(now, "Aeg sai otsa!");
    return;
  }

  for (byte i = 0; i < COUNT; i++) {
    if (!gameButtons[i].justPressed) continue;

    tone(PIEZO_PIN, NOTE_HZ[i], 140);
    if (i != sequence[inputIndex]) {
      loseGame(now, "Vale nupp!");
      return;
    }
    inputIndex++;
    lastInputAt = now;  // uus ajalimiit iga jargmise vajutuse jaoks

    if (inputIndex == sequenceLength) {
      state = ROUND_COMPLETE;
      allLedsOff();
      roundCompletedAt = now;
      lcdLine(0, "Tubli, oige jada!");
      char line[17];
      snprintf(line, sizeof(line), "Punkte: %u", (unsigned int)sequenceLength);
      lcdLine(1, line);
      tone(PIEZO_PIN, 784, 180);
    } else {
      char line[17];
      snprintf(line, sizeof(line), "Sisestus: %u/%u",
               (unsigned int)inputIndex, (unsigned int)sequenceLength);
      lcdLine(1, line);
    }
    return;
  }
}

void updateLedOutputs(unsigned long now) {
  if (state == PLAYER_INPUT) {
    for (byte i = 0; i < COUNT; i++) {
      digitalWrite(LED_PINS[i], gameButtons[i].pressed ? HIGH : LOW);
    }
  } else if (state == GAME_OVER) {
    // Kolm yhist vilgatust ebaonnestumise jarel.
    unsigned long t = now - gameOverAt;
    bool flashOn = (t < 900 && (t / 150) % 2 == 0);
    for (byte i = 0; i < COUNT; i++) digitalWrite(LED_PINS[i], flashOn ? HIGH : LOW);
  }
}

void encoderTurn(int8_t direction) {
  if (state != CHOOSE_DIFFICULTY) return;
  // Kui pooramine toimub teistpidi, vaheta siin + ja -.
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
  if (state == CHOOSE_DIFFICULTY || state == GAME_OVER) {
    startGame(now);
  }
}

void encoderLongPress(unsigned long now) {
  if (state == GAME_OVER) {
    allLedsOff();
    noTone(PIEZO_PIN);
    state = CHOOSE_DIFFICULTY;
    showDifficulty();
  } else if (state != CHOOSE_DIFFICULTY) {
    startGame(now);  // mangu ajal pikk vajutus = uus mang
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
  randomSeed(analogRead(A0));  // A0 jaetakse vabaks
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
    case SHOW_SEQUENCE:
      updateSequencePlayback(now);
      break;
    case PLAYER_INPUT:
      updatePlayerInput(now);
      break;
    case ROUND_COMPLETE:
      if (now - roundCompletedAt >= 750) beginRound(now);
      break;
    case GAME_OVER:
      break;
  }

  updateLedOutputs(now);
}

#include <LiquidCrystal.h>

const byte PULSE_PIN  = 2;
const byte BUZZER_PIN = 3;
const byte RESET_PIN  = 4;

LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

const unsigned long SAMPLE_INTERVAL_MS   = 1000;
const unsigned long MIN_PULSE_SPACING_US = 200;

const unsigned int  CLICK_FREQUENCY_HZ = 4000;
const unsigned int  CLICK_DURATION_MS  = 6;
const unsigned int  CLICK_GAP_MS       = 4;
const byte          MAX_CLICK_QUEUE    = 5;

const unsigned long DEBOUNCE_MS = 50;

volatile unsigned long totalCounts             = 0;
volatile unsigned int  countsThisSecond        = 0;
volatile unsigned long lastAcceptedPulseMicros = 0;
volatile byte          clickQueue              = 0;

unsigned int  cps = 0;
unsigned long cpm = 0;

unsigned int  secondHistory[60];
byte          historyIndex          = 0;
byte          secondsStored         = 0;
unsigned long rolling60SecondCounts = 0;

unsigned long lastSampleMillis = 0;

bool          buzzerActive          = false;
bool          buzzerInRest          = false;
unsigned long buzzerStartMillis     = 0;
unsigned long buzzerRestStartMillis = 0;

bool          lastButtonReading  = HIGH;
bool          buttonState        = HIGH;
unsigned long lastDebounceMillis = 0;

// ---------------------------------------------------------------------------

void pulseISR() {
  unsigned long nowMicros = micros();

  if ((unsigned long)(nowMicros - lastAcceptedPulseMicros) >= MIN_PULSE_SPACING_US) {
    lastAcceptedPulseMicros = nowMicros;
    totalCounts++;
    countsThisSecond++;

    if (clickQueue < MAX_CLICK_QUEUE) {
      clickQueue++;
    }
  }
}

// ---------------------------------------------------------------------------

void doReset() {
  noTone(BUZZER_PIN);
  buzzerActive = false;
  buzzerInRest = false;

  // First clear — stops accumulation from this point
  noInterrupts();
  totalCounts             = 0;
  countsThisSecond        = 0;
  clickQueue              = 0;
  lastAcceptedPulseMicros = 0;
  interrupts();

  cps                   = 0;
  cpm                   = 0;
  historyIndex          = 0;
  secondsStored         = 0;
  rolling60SecondCounts = 0;

  for (byte i = 0; i < 60; i++) {
    secondHistory[i] = 0;
  }

  Serial.println("--- RESET ---");

  printPaddedLine(0, "** RESET **");
  printPaddedLine(1, "");
  delay(600);

  // Second clear — flushes anything the ISR accumulated during delay()
  noInterrupts();
  countsThisSecond = 0;
  totalCounts      = 0;
  clickQueue       = 0;
  interrupts();

  lastSampleMillis = millis();

  printPaddedLine(0, "CPM:0");
  printPaddedLine(1, "S:0     T:0");
}

// ---------------------------------------------------------------------------

void checkResetButton() {
  bool reading            = digitalRead(RESET_PIN);
  unsigned long nowMillis = millis();

  if (reading != lastButtonReading) {
    lastDebounceMillis = nowMillis;
  }

  if ((nowMillis - lastDebounceMillis) >= DEBOUNCE_MS) {
    if (reading != buttonState) {
      buttonState = reading;

      if (buttonState == LOW) {
        doReset();
      }
    }
  }

  lastButtonReading = reading;
}

// ---------------------------------------------------------------------------

void handleBuzzer() {
  unsigned long nowMillis = millis();

  if (buzzerActive && (nowMillis - buzzerStartMillis) >= CLICK_DURATION_MS) {
    noTone(BUZZER_PIN);
    buzzerActive          = false;
    buzzerInRest          = true;
    buzzerRestStartMillis = nowMillis;
  }

  if (buzzerInRest && (nowMillis - buzzerRestStartMillis) >= CLICK_GAP_MS) {
    buzzerInRest = false;
  }

  if (!buzzerActive && !buzzerInRest) {
    bool startClick = false;

    noInterrupts();
    if (clickQueue > 0) {
      clickQueue--;
      startClick = true;
    }
    interrupts();

    if (startClick) {
      tone(BUZZER_PIN, CLICK_FREQUENCY_HZ);
      buzzerStartMillis = nowMillis;
      buzzerActive      = true;
    }
  }
}

// ---------------------------------------------------------------------------

void updateCPM(unsigned int latestCPS) {
  if (secondsStored < 60) {
    secondsStored++;
  } else {
    rolling60SecondCounts -= secondHistory[historyIndex];
  }

  secondHistory[historyIndex] = latestCPS;
  rolling60SecondCounts      += latestCPS;

  historyIndex++;
  if (historyIndex >= 60) {
    historyIndex = 0;
  }

  if (secondsStored < 60) {
    cpm = (rolling60SecondCounts * 60UL) / secondsStored;
  } else {
    cpm = rolling60SecondCounts;
  }
}

// ---------------------------------------------------------------------------

void printPaddedLine(byte row, const char text[]) {
  lcd.setCursor(0, row);
  byte i = 0;
  while (text[i] != '\0' && i < 16) {
    lcd.print(text[i]);
    i++;
  }
  while (i < 16) {
    lcd.print(' ');
    i++;
  }
}

// ---------------------------------------------------------------------------

void updateLCD(unsigned long totalCopy) {
  char line1[17];
  char line2[24];

  snprintf(line1, sizeof(line1), "CPM:%lu", cpm);

  if (totalCopy < 100000UL) {
    snprintf(line2, sizeof(line2), "S:%-5u T:%lu",  cps, totalCopy);
  } else if (totalCopy < 10000000UL) {
    snprintf(line2, sizeof(line2), "S:%-5u T:%luK", cps, totalCopy / 1000UL);
  } else {
    snprintf(line2, sizeof(line2), "S:%-5u T:%luM", cps, totalCopy / 1000000UL);
  }

  printPaddedLine(0, line1);
  printPaddedLine(1, line2);
}

// ---------------------------------------------------------------------------

void updateSerial(unsigned long totalCopy) {
  Serial.print("CPS: ");
  Serial.print(cps);
  Serial.print(" | CPM: ");
  Serial.print(cpm);
  Serial.print(" | Total counts: ");
  Serial.println(totalCopy);
}

// ---------------------------------------------------------------------------

void setup() {
  pinMode(PULSE_PIN,  INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RESET_PIN,  INPUT_PULLUP);

  digitalWrite(BUZZER_PIN, LOW);

  for (byte i = 0; i < 60; i++) {
    secondHistory[i] = 0;
  }

  Serial.begin(115200);

  lcd.begin(16, 2);
  printPaddedLine(0, "Geiger Counter");
  printPaddedLine(1, "Starting...");

  tone(BUZZER_PIN, 2500);
  delay(80);
  noTone(BUZZER_PIN);
  delay(1000);

  attachInterrupt(digitalPinToInterrupt(PULSE_PIN), pulseISR, FALLING);

  lastSampleMillis = millis();

  printPaddedLine(0, "CPM:0");
  printPaddedLine(1, "S:0     T:0");
}

// ---------------------------------------------------------------------------

void loop() {
  handleBuzzer();
  checkResetButton();

  unsigned long nowMillis = millis();

  if ((unsigned long)(nowMillis - lastSampleMillis) >= SAMPLE_INTERVAL_MS) {

    if ((unsigned long)(nowMillis - lastSampleMillis) > SAMPLE_INTERVAL_MS * 2UL) {
      lastSampleMillis = nowMillis;
    } else {
      lastSampleMillis += SAMPLE_INTERVAL_MS;
    }

    unsigned int  capturedCounts;
    unsigned long totalCopy;

    noInterrupts();
    capturedCounts   = countsThisSecond;
    countsThisSecond = 0;
    totalCopy        = totalCounts;
    interrupts();

    cps = capturedCounts;

    updateCPM(cps);
    updateLCD(totalCopy);
    updateSerial(totalCopy);
  }
}

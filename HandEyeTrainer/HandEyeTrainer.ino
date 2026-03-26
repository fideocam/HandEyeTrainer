/*
 * Hand-eye coordination trainer
 *
 * Hardware: N MFRC522 RFID readers (shared SPI) + one LED per reader.
 * A random LED lights; place the tag on that reader within ROUND_MS.
 * Session lasts SESSION_MS; score counts successful reads in time.
 *
 * Library: "MFRC522" by GithubCommunity (Library Manager).
 *
 * Wiring (each RC522): SCK->13, MISO->12, MOSI->11, SS and RST per table below.
 * LEDs: current-limiting resistors (e.g. 220 Ω) to each LED_PIN.
 *
 * Set NUM_READERS below and fill SS_PINS, RST_PINS, LED_PINS with that many
 * entries each (see README.md for pin budget and wiring).
 */

#include <SPI.h>
#include <MFRC522.h>

// ---------------------------------------------------------------------------
// Configuration
// ---------------------------------------------------------------------------

/** How many RC522 + LED pairs are wired (must match array lengths below). */
#define NUM_READERS 4

#if NUM_READERS < 1
#error NUM_READERS must be at least 1
#endif

// SPI shared; unique SS (SDA) and RST per reader — one entry per reader.
static const uint8_t SS_PINS[NUM_READERS] = {10, 8, 6, 4};
static const uint8_t RST_PINS[NUM_READERS] = {9, 7, 5, 3};
// LEDs next to each reader (no overlap with SPI or RC522 pins).
static const uint8_t LED_PINS[NUM_READERS] = {A0, A1, A2, A3};

static const unsigned long SESSION_MS = 60000UL;
static const unsigned long ROUND_MS = 5000UL;
// Brief pause between rounds (ms).
static const unsigned long BETWEEN_ROUNDS_MS = 150UL;
// After a hit, wait for tag to leave the reader so the same read is not counted twice.
static const unsigned long REMOVE_TAG_TIMEOUT_MS = 5000UL;

static MFRC522** readers = nullptr;

// ---------------------------------------------------------------------------
// State
// ---------------------------------------------------------------------------

static unsigned long sessionStartMs;
static uint16_t score;
static bool sessionFinished;

// ---------------------------------------------------------------------------

static void waitForCardRemoved(uint8_t idx) {
  unsigned long t0 = millis();
  while (millis() - t0 < REMOVE_TAG_TIMEOUT_MS) {
    if (!readers[idx]->PICC_IsNewCardPresent()) {
      return;
    }
    delay(20);
  }
}

static void showResults() {
  for (uint8_t i = 0; i < NUM_READERS; i++) {
    digitalWrite(LED_PINS[i], LOW);
  }
  Serial.println();
  Serial.println(F("========== Session over =========="));
  Serial.print(F("Successful hits: "));
  Serial.println(score);
  Serial.println(F("=================================="));

  // Short celebration: blink all LEDs a few times
  for (uint8_t b = 0; b < 6; b++) {
    for (uint8_t i = 0; i < NUM_READERS; i++) {
      digitalWrite(LED_PINS[i], (b & 1) ? HIGH : LOW);
    }
    delay(120);
  }
  for (uint8_t i = 0; i < NUM_READERS; i++) {
    digitalWrite(LED_PINS[i], LOW);
  }
}

void setup() {
  Serial.begin(115200);

  // Unconnected analog pin for RNG seed (tie to GND via 10k if readings are noisy).
  randomSeed(analogRead(A6));

  for (uint8_t i = 0; i < NUM_READERS; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }

  SPI.begin();
  readers = new MFRC522*[NUM_READERS];
  for (uint8_t i = 0; i < NUM_READERS; i++) {
    readers[i] = new MFRC522(SS_PINS[i], RST_PINS[i]);
    readers[i]->PCD_Init();
    delay(4);
  }

  sessionFinished = false;
  score = 0;
  sessionStartMs = millis();

  Serial.println(F("Hand-eye trainer"));
  Serial.print(F("Readers: "));
  Serial.println(NUM_READERS);
  Serial.print(F("Session: "));
  Serial.print(SESSION_MS / 1000);
  Serial.print(F(" s | Round window: "));
  Serial.print(ROUND_MS / 1000);
  Serial.println(F(" s"));
  Serial.println(F("Move the tag to the lit reader. Good luck!"));
  Serial.println();
}

void loop() {
  if (sessionFinished) {
    delay(200);
    return;
  }

  unsigned long now = millis();
  if (now - sessionStartMs >= SESSION_MS) {
    sessionFinished = true;
    showResults();
    return;
  }

  uint8_t target = static_cast<uint8_t>(random(0, NUM_READERS));
  digitalWrite(LED_PINS[target], HIGH);

  unsigned long roundStart = millis();
  bool hit = false;

  while (millis() - roundStart < ROUND_MS) {
    now = millis();
    if (now - sessionStartMs >= SESSION_MS) {
      break;
    }

    if (readers[target]->PICC_IsNewCardPresent() &&
        readers[target]->PICC_ReadCardSerial()) {
      hit = true;
      score++;
      Serial.print(F("+1 hit | total: "));
      Serial.println(score);
      readers[target]->PICC_HaltA();
      readers[target]->PCD_StopCrypto1();
      break;
    }
  }

  digitalWrite(LED_PINS[target], LOW);

  if (hit) {
    waitForCardRemoved(target);
  }

  if (millis() - sessionStartMs >= SESSION_MS) {
    sessionFinished = true;
    showResults();
    return;
  }

  delay(BETWEEN_ROUNDS_MS);
}

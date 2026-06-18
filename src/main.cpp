#include <Arduino.h>
#include <BleKeyboard.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "ButtonConfig.h"
#include "ButtonDebouncer.h"
#include "WebConfig.h"

namespace {

constexpr uint8_t kButtonPins[] = {D0, D1, D2};
constexpr uint8_t kSleepTogglePin = D3;
constexpr gpio_num_t kSleepToggleGpio = GPIO_NUM_4;
constexpr unsigned long kDebounceMs = 25;
constexpr unsigned long kSleepDebounceMs = 80;

constexpr char kButtonLabels[][3] = {"D0", "D1", "D2"};

BleKeyboard bleKeyboard("COMPUTAH Macropad", "Macropad", 100);

ButtonDebouncer buttons[] = {
    ButtonDebouncer(kDebounceMs),
    ButtonDebouncer(kDebounceMs),
    ButtonDebouncer(kDebounceMs),
};

ButtonDebouncer sleepToggle(kSleepDebounceMs);

PadConfig padConfig;

bool bleWasConnected = false;
bool dictationModifiersHeld = false;
bool dictationEnterPending = false;
unsigned long dictationEnterDueMs = 0;

constexpr unsigned long kBleAdvertisingBlinkMs = 500;

#ifndef LED_BUILTIN
constexpr uint8_t kBleStatusLedPin = 21;
#else
constexpr uint8_t kBleStatusLedPin = LED_BUILTIN;
#endif

unsigned long bleLedLastToggleMs = 0;
bool bleLedBlinkOn = false;

void setBleConnectedLed(bool connected) {
  // XIAO ESP32S3 user LED is active-low: LOW = on, HIGH = off.
  if (connected) {
    digitalWrite(kBleStatusLedPin, LOW);
    return;
  }

  bleLedLastToggleMs = millis();
  bleLedBlinkOn = false;
  digitalWrite(kBleStatusLedPin, HIGH);
}

void updateBleStatusLed() {
  if (bleKeyboard.isConnected()) {
    return;
  }

  const unsigned long now = millis();
  if (now - bleLedLastToggleMs < kBleAdvertisingBlinkMs) {
    return;
  }

  bleLedLastToggleMs = now;
  bleLedBlinkOn = !bleLedBlinkOn;
  digitalWrite(kBleStatusLedPin, bleLedBlinkOn ? LOW : HIGH);
}

void handleDictationPressed(bool bleConnected) {
  Serial.println("Dictation pressed (hold Opt+Cmd)");

  if (!bleConnected) {
    return;
  }

  bleKeyboard.press(KEY_LEFT_ALT);
  bleKeyboard.press(KEY_LEFT_GUI);
  dictationModifiersHeld = true;
}

void releaseDictation() {
  if (dictationModifiersHeld) {
    bleKeyboard.release(KEY_LEFT_GUI);
    bleKeyboard.release(KEY_LEFT_ALT);
    dictationModifiersHeld = false;
    dictationEnterPending = true;
    dictationEnterDueMs = millis() + padConfig.enterDelayMs;
    Serial.printf("Dictation released — Enter in %u ms\n", padConfig.enterDelayMs);
    return;
  }

  Serial.println("Dictation released");
}

void updateDictationEnter() {
  if (!dictationEnterPending || !bleKeyboard.isConnected()) {
    return;
  }

  if (millis() < dictationEnterDueMs) {
    return;
  }

  dictationEnterPending = false;
  bleKeyboard.write(KEY_RETURN);
  Serial.println("Dictation sent Enter");
}

void logBleConnectionChanges() {
  const bool connected = bleKeyboard.isConnected();
  if (connected == bleWasConnected) {
    return;
  }

  bleWasConnected = connected;
  setBleConnectedLed(connected);
  if (!connected) {
    dictationEnterPending = false;
  }
  Serial.println(connected ? "BLE connected — macropad ready." : "BLE disconnected — advertising again.");
}

void enterDeepSleep() {
  if (bleKeyboard.isConnected()) {
    bleKeyboard.releaseAll();
    dictationModifiersHeld = false;
    dictationEnterPending = false;
    delay(20);
  }

  bleKeyboard.end();
  delay(100);

  setBleConnectedLed(false);

  pinMode(kSleepTogglePin, INPUT_PULLUP);
  rtc_gpio_pullup_en(kSleepToggleGpio);
  rtc_gpio_pulldown_dis(kSleepToggleGpio);
  esp_sleep_enable_ext0_wakeup(kSleepToggleGpio, 1);

  Serial.println("Entering deep sleep. Flip D3 toggle open/high to wake.");
  Serial.flush();
  esp_deep_sleep_start();
}

void setupPins() {
  for (uint8_t pin : kButtonPins) {
    pinMode(pin, INPUT_PULLUP);
  }

  pinMode(kSleepTogglePin, INPUT_PULLUP);
  pinMode(kBleStatusLedPin, OUTPUT);
  setBleConnectedLed(false);
}

void handleButtonPressed(size_t index, bool bleConnected) {
  const ButtonSlotConfig& slot = padConfig.buttons[index];
  const char* label = padConfigButtonLabel(index, slot);

  if (slot.mode == ButtonMode::DictationHold) {
    handleDictationPressed(bleConnected);
    return;
  }

  Serial.printf("%s pressed (%s)\n", kButtonLabels[index], label);
  if (bleConnected && slot.hidKey != 0) {
    bleKeyboard.press(slot.hidKey);
  }
}

void handleButtonReleased(size_t index, bool bleConnected) {
  const ButtonSlotConfig& slot = padConfig.buttons[index];
  const char* label = padConfigButtonLabel(index, slot);

  if (slot.mode == ButtonMode::DictationHold) {
    if (bleConnected) {
      releaseDictation();
    } else {
      dictationModifiersHeld = false;
      dictationEnterPending = false;
      Serial.println("Dictation released (not connected)");
    }
    return;
  }

  Serial.printf("%s released (%s)\n", kButtonLabels[index], label);
  if (bleConnected && slot.hidKey != 0) {
    bleKeyboard.release(slot.hidKey);
  }
}

void scanButtons() {
  const unsigned long now = millis();
  const bool bleConnected = bleKeyboard.isConnected();

  for (size_t i = 0; i < PadConfig::kButtonCount; ++i) {
    const bool levelHigh = digitalRead(kButtonPins[i]) == HIGH;
    const ButtonEvent event = buttons[i].update(levelHigh, now);

    if (event.pressed) {
      handleButtonPressed(i, bleConnected);
    }

    if (event.released) {
      handleButtonReleased(i, bleConnected);
    }
  }
}

void scanSleepToggle() {
  const bool levelHigh = digitalRead(kSleepTogglePin) == HIGH;
  const ButtonEvent event = sleepToggle.update(levelHigh, millis());

  if (event.pressed) {
    Serial.println("D3 toggle ON (closed to GND)");
  }

  if (event.released) {
    Serial.println("D3 toggle OFF (open, HIGH)");
  }

  if (event.pressed || sleepToggle.isPressed()) {
    enterDeepSleep();
  }
}

void printStartupHelp() {
  Serial.println("XIAO ESP32S3 macropad started.");
  Serial.println("Bluetooth name: COMPUTAH Macropad");
  Serial.println("Onboard LED: blinking = searching, solid on = connected.");
  Serial.println("Pair in System Settings -> Bluetooth, then wait for \"BLE connected\".");
  Serial.printf(
      "D0=%s, D1=%s, D2=%s, enter delay=%u ms\n",
      padConfigButtonLabel(0, padConfig.buttons[0]),
      padConfigButtonLabel(1, padConfig.buttons[1]),
      padConfigButtonLabel(2, padConfig.buttons[2]),
      padConfig.enterDelayMs);
  Serial.println("Setup: hold D1+D2 for 3s at power-on -> Wi-Fi COMPUTAH-Setup -> http://1.1.1.1");
  Serial.printf(
      "D3 toggle initial state: %s\n",
      digitalRead(kSleepTogglePin) == HIGH ? "OFF (open, HIGH)" : "ON (closed, LOW)");
}

} // namespace

void setup() {
  Serial.begin(115200);
  delay(100);

  setupPins();
  padConfigLoad(padConfig);

  if (waitForSetupModeGesture(kButtonPins[1], kButtonPins[2], kBleStatusLedPin)) {
    webConfigBegin(padConfig);
    Serial.println("Setup mode: configure at http://1.1.1.1");
    return;
  }

  bleKeyboard.begin();
  printStartupHelp();
}

void loop() {
  if (webConfigIsActive()) {
    webConfigLoop();
    updateSetupModeLed(kBleStatusLedPin);
    delay(5);
    return;
  }

  scanSleepToggle();
  logBleConnectionChanges();
  updateBleStatusLed();
  updateDictationEnter();
  scanButtons();
  delay(5);
}

#include "WebConfig.h"

#include <WebServer.h>
#include <WiFi.h>

namespace {

constexpr unsigned long kSetupHoldMs = 3000;
constexpr unsigned long kSetupWindowMs = 800;
constexpr unsigned long kSetupLedBlinkMs = 120;

WebServer server(80);
PadConfig* activeConfig = nullptr;
bool setupActive = false;

unsigned long setupLedLastToggleMs = 0;
bool setupLedOn = false;

const char* htmlPage() {
  return R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>COMPUTAH Macropad Setup</title>
  <style>
    body { font-family: -apple-system, sans-serif; margin: 1.5rem; max-width: 32rem; line-height: 1.4; }
    h1 { font-size: 1.25rem; }
    label { display: block; margin-top: 1rem; font-weight: 600; }
    select, input[type=range] { width: 100%; margin-top: 0.35rem; font-size: 1rem; }
    .row { margin-top: 1.25rem; display: flex; gap: 0.75rem; flex-wrap: wrap; }
    button { font-size: 1rem; padding: 0.6rem 1rem; border-radius: 8px; border: 1px solid #ccc; cursor: pointer; }
    button.primary { background: #111; color: #fff; border-color: #111; }
    .hint { color: #555; font-size: 0.9rem; margin-top: 0.25rem; }
    #delayVal { font-weight: 600; }
  </style>
</head>
<body>
  <h1>COMPUTAH Macropad Setup</h1>
  <p>Choose what each button does, then tap <strong>Save</strong>. The pad will restart and work over Bluetooth again.</p>

  <form method="POST" action="/save">
    <label for="d0">Button D0 (left)</label>
    <select id="d0" name="d0">
      <option value="dictation">Dictation — hold Option+Command, Enter after release</option>
      <option value="f13">Shortcut key F13</option>
      <option value="f14">Shortcut key F14 (e.g. Paste macro)</option>
      <option value="f15">Shortcut key F15 (e.g. Undo macro)</option>
      <option value="f16">Shortcut key F16 (e.g. Screenshot macro)</option>
      <option value="f17">Shortcut key F17 (e.g. Spotlight macro)</option>
      <option value="f18">Shortcut key F18</option>
      <option value="f19">Shortcut key F19</option>
      <option value="enter">Enter</option>
      <option value="esc">Escape</option>
      <option value="tab">Tab</option>
      <option value="space">Space</option>
    </select>

    <label for="d1">Button D1 (middle)</label>
    <select id="d1" name="d1">
      <option value="f13">Shortcut key F13</option>
      <option value="f14">Shortcut key F14 (e.g. Paste macro)</option>
      <option value="f15">Shortcut key F15 (e.g. Undo macro)</option>
      <option value="f16">Shortcut key F16 (e.g. Screenshot macro)</option>
      <option value="f17">Shortcut key F17 (e.g. Spotlight macro)</option>
      <option value="f18">Shortcut key F18</option>
      <option value="f19">Shortcut key F19</option>
      <option value="enter">Enter</option>
      <option value="esc">Escape</option>
      <option value="tab">Tab</option>
      <option value="space">Space</option>
    </select>

    <label for="d2">Button D2 (right)</label>
    <select id="d2" name="d2">
      <option value="f13">Shortcut key F13</option>
      <option value="f14">Shortcut key F14 (e.g. Paste macro)</option>
      <option value="f15">Shortcut key F15 (e.g. Undo macro)</option>
      <option value="f16">Shortcut key F16 (e.g. Screenshot macro)</option>
      <option value="f17">Shortcut key F17 (e.g. Spotlight macro)</option>
      <option value="f18">Shortcut key F18</option>
      <option value="f19">Shortcut key F19</option>
      <option value="enter">Enter</option>
      <option value="esc">Escape</option>
      <option value="tab">Tab</option>
      <option value="space">Space</option>
    </select>

    <label for="delay">Enter delay after D0 release (dictation only)</label>
    <input id="delay" name="delay" type="range" min="500" max="2000" step="100" value="1000"
           oninput="document.getElementById('delayVal').textContent = this.value + ' ms'">
    <div class="hint"><span id="delayVal">1000 ms</span> — time before Enter is sent after you release D0.</div>

    <div class="row">
      <button class="primary" type="submit">Save and restart</button>
    </div>
  </form>

  <form method="POST" action="/reset" onsubmit="return confirm('Reset all button settings to factory defaults?');">
    <div class="row">
      <button type="submit">Reset to defaults</button>
    </div>
  </form>

  <p class="hint">Wi-Fi: COMPUTAH-Setup · Open <a href="http://1.1.1.1">1.1.1.1</a> if this page did not open automatically.</p>

  <script>
    const params = new URLSearchParams(window.location.search);
    for (const id of ['d0', 'd1', 'd2']) {
      const v = params.get(id);
      if (v) {
        const el = document.getElementById(id);
        if (el) el.value = v;
      }
    }
    const delay = params.get('delay');
    if (delay) {
      const el = document.getElementById('delay');
      el.value = delay;
      document.getElementById('delayVal').textContent = delay + ' ms';
    }
  </script>
</body>
</html>)HTML";
}

void redirectWithConfig(const PadConfig& config) {
  String url = "/?d0=";
  url += padConfigPresetId(config.buttons[0], 0);
  url += "&d1=";
  url += padConfigPresetId(config.buttons[1], 1);
  url += "&d2=";
  url += padConfigPresetId(config.buttons[2], 2);
  url += "&delay=";
  url += String(config.enterDelayMs);
  server.sendHeader("Location", url);
  server.send(303, "text/plain", "");
}

void handleRoot() {
  if (activeConfig != nullptr && server.args() == 0) {
    redirectWithConfig(*activeConfig);
    return;
  }
  server.send(200, "text/html", htmlPage());
}

bool applyFormToConfig() {
  if (activeConfig == nullptr) {
    return false;
  }

  const String d0 = server.arg("d0");
  const String d1 = server.arg("d1");
  const String d2 = server.arg("d2");
  const String delay = server.arg("delay");

  if (!padConfigApplyPreset(activeConfig->buttons[0], d0.c_str()) ||
      !padConfigApplyPreset(activeConfig->buttons[1], d1.c_str()) ||
      !padConfigApplyPreset(activeConfig->buttons[2], d2.c_str())) {
    return false;
  }

  uint16_t delayMs = PadConfig::kDefaultEnterDelayMs;
  if (!padConfigParseEnterDelayMs(delay.c_str(), delayMs)) {
    return false;
  }

  activeConfig->enterDelayMs = delayMs;
  return true;
}

void handleSave() {
  if (!applyFormToConfig()) {
    server.send(400, "text/plain", "Invalid settings. Go back and try again.");
    return;
  }

  if (!padConfigSave(*activeConfig)) {
    server.send(500, "text/plain", "Could not save settings.");
    return;
  }

  server.send(200, "text/html",
              "<!DOCTYPE html><html><body><h1>Saved</h1><p>Restarting macropad..."
              "</p></body></html>");
  delay(500);
  ESP.restart();
}

void handleReset() {
  padConfigClearStorage();
  server.send(200, "text/html",
              "<!DOCTYPE html><html><body><h1>Reset</h1><p>Restarting with factory defaults..."
              "</p></body></html>");
  delay(500);
  ESP.restart();
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

} // namespace

bool waitForSetupModeGesture(uint8_t d1Pin, uint8_t d2Pin, uint8_t ledPin) {
  const unsigned long bootMs = millis();
  unsigned long holdStartMs = 0;

  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, HIGH);

  while (millis() - bootMs < kSetupWindowMs + kSetupHoldMs) {
    const bool d1Down = digitalRead(d1Pin) == LOW;
    const bool d2Down = digitalRead(d2Pin) == LOW;
    const bool bothDown = d1Down && d2Down;

    if (bothDown) {
      if (holdStartMs == 0) {
        holdStartMs = millis();
      }

      if (millis() - holdStartMs >= kSetupHoldMs) {
        digitalWrite(ledPin, HIGH);
        return true;
      }

      if (millis() - setupLedLastToggleMs >= kSetupLedBlinkMs) {
        setupLedLastToggleMs = millis();
        setupLedOn = !setupLedOn;
        digitalWrite(ledPin, setupLedOn ? LOW : HIGH);
      }
    } else {
      if (holdStartMs == 0 && millis() - bootMs > kSetupWindowMs) {
        digitalWrite(ledPin, HIGH);
        return false;
      }
      holdStartMs = 0;
      digitalWrite(ledPin, HIGH);
    }

    delay(10);
  }

  digitalWrite(ledPin, HIGH);
  return false;
}

void webConfigBegin(PadConfig& config) {
  activeConfig = &config;
  setupActive = true;
  setupLedLastToggleMs = millis();
  setupLedOn = false;

  WiFi.mode(WIFI_AP);
  const IPAddress localIp(1, 1, 1, 1);
  const IPAddress gateway(1, 1, 1, 1);
  const IPAddress subnet(255, 255, 255, 0);
  WiFi.softAPConfig(localIp, gateway, subnet);
  WiFi.softAP(kSetupApSsid, kSetupApPassword);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/reset", HTTP_POST, handleReset);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("Setup mode: Wi-Fi COMPUTAH-Setup");
  Serial.print("Open http://");
  Serial.println(WiFi.softAPIP());
}

void webConfigLoop() {
  server.handleClient();
}

bool webConfigIsActive() {
  return setupActive;
}

void updateSetupModeLed(uint8_t ledPin) {
  if (!setupActive) {
    return;
  }

  const unsigned long now = millis();
  if (now - setupLedLastToggleMs < kSetupLedBlinkMs) {
    return;
  }

  setupLedLastToggleMs = now;
  setupLedOn = !setupLedOn;
  digitalWrite(ledPin, setupLedOn ? LOW : HIGH);
}

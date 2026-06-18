#pragma once

#include <Arduino.h>
#include <stdint.h>

enum class ButtonMode : uint8_t {
  DictationHold = 0,
  SimpleKey = 1,
};

struct ButtonSlotConfig {
  ButtonMode mode = ButtonMode::SimpleKey;
  uint8_t hidKey = 0;
};

struct PadConfig {
  static constexpr size_t kButtonCount = 3;
  static constexpr uint16_t kDefaultEnterDelayMs = 1000;
  static constexpr uint16_t kMinEnterDelayMs = 500;
  static constexpr uint16_t kMaxEnterDelayMs = 2000;

  ButtonSlotConfig buttons[kButtonCount];
  uint16_t enterDelayMs = kDefaultEnterDelayMs;
};

void padConfigSetDefaults(PadConfig& config);
bool padConfigLoad(PadConfig& config);
bool padConfigSave(const PadConfig& config);
void padConfigClearStorage();

bool padConfigApplyPreset(ButtonSlotConfig& slot, const char* presetId);
const char* padConfigPresetId(const ButtonSlotConfig& slot, size_t buttonIndex);

const char* padConfigButtonLabel(size_t buttonIndex, const ButtonSlotConfig& slot);

bool padConfigParseEnterDelayMs(const char* value, uint16_t& outMs);

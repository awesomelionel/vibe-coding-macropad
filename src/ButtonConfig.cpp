#include "ButtonConfig.h"

#include <BleKeyboard.h>
#include <Preferences.h>
#include <string.h>

namespace {

constexpr char kPrefsNamespace[] = "macropad";
constexpr uint32_t kConfigVersion = 1;
constexpr char kKeyVersion[] = "cfg_ver";
constexpr char kKeyEnterDelay[] = "enter_ms";
constexpr char kKeyButtonMode[] = "b%d_mode";
constexpr char kKeyButtonKey[] = "b%d_key";

struct PresetEntry {
  const char* id;
  ButtonMode mode;
  uint8_t hidKey;
};

constexpr PresetEntry kPresets[] = {
    {"dictation", ButtonMode::DictationHold, 0},
    {"f13", ButtonMode::SimpleKey, KEY_F13},
    {"f14", ButtonMode::SimpleKey, KEY_F14},
    {"f15", ButtonMode::SimpleKey, KEY_F15},
    {"f16", ButtonMode::SimpleKey, KEY_F16},
    {"f17", ButtonMode::SimpleKey, KEY_F17},
    {"f18", ButtonMode::SimpleKey, KEY_F18},
    {"f19", ButtonMode::SimpleKey, KEY_F19},
    {"enter", ButtonMode::SimpleKey, KEY_RETURN},
    {"esc", ButtonMode::SimpleKey, KEY_ESC},
    {"tab", ButtonMode::SimpleKey, KEY_TAB},
    {"space", ButtonMode::SimpleKey, ' '},
    {"paste", ButtonMode::SimpleKey, KEY_F14},
    {"undo", ButtonMode::SimpleKey, KEY_F15},
    {"screenshot", ButtonMode::SimpleKey, KEY_F16},
    {"spotlight", ButtonMode::SimpleKey, KEY_F17},
};

const PresetEntry* findPreset(const char* presetId) {
  if (presetId == nullptr) {
    return nullptr;
  }

  for (const PresetEntry& preset : kPresets) {
    if (strcmp(preset.id, presetId) == 0) {
      return &preset;
    }
  }

  return nullptr;
}

const PresetEntry* findPresetForSlot(const ButtonSlotConfig& slot) {
  for (const PresetEntry& preset : kPresets) {
    if (preset.mode == slot.mode && preset.hidKey == slot.hidKey) {
      return &preset;
    }
  }

  return nullptr;
}

void writeSlot(Preferences& prefs, size_t index, const ButtonSlotConfig& slot) {
  char keyMode[16];
  char keyHid[16];
  snprintf(keyMode, sizeof(keyMode), kKeyButtonMode, static_cast<int>(index));
  snprintf(keyHid, sizeof(keyHid), kKeyButtonKey, static_cast<int>(index));
  prefs.putUChar(keyMode, static_cast<uint8_t>(slot.mode));
  prefs.putUChar(keyHid, slot.hidKey);
}

bool readSlot(Preferences& prefs, size_t index, ButtonSlotConfig& slot) {
  char keyMode[16];
  char keyHid[16];
  snprintf(keyMode, sizeof(keyMode), kKeyButtonMode, static_cast<int>(index));
  snprintf(keyHid, sizeof(keyHid), kKeyButtonKey, static_cast<int>(index));

  if (!prefs.isKey(keyMode) || !prefs.isKey(keyHid)) {
    return false;
  }

  slot.mode = static_cast<ButtonMode>(prefs.getUChar(keyMode, 0));
  slot.hidKey = prefs.getUChar(keyHid, 0);
  return true;
}

} // namespace

void padConfigSetDefaults(PadConfig& config) {
  config.buttons[0].mode = ButtonMode::DictationHold;
  config.buttons[0].hidKey = 0;
  config.buttons[1].mode = ButtonMode::SimpleKey;
  config.buttons[1].hidKey = KEY_F14;
  config.buttons[2].mode = ButtonMode::SimpleKey;
  config.buttons[2].hidKey = KEY_F15;
  config.enterDelayMs = PadConfig::kDefaultEnterDelayMs;
}

bool padConfigLoad(PadConfig& config) {
  Preferences prefs;
  if (!prefs.begin(kPrefsNamespace, true)) {
    padConfigSetDefaults(config);
    return false;
  }

  const uint32_t version = prefs.getUInt(kKeyVersion, 0);
  if (version != kConfigVersion) {
    prefs.end();
    padConfigSetDefaults(config);
    return false;
  }

  PadConfig loaded;
  padConfigSetDefaults(loaded);
  loaded.enterDelayMs = prefs.getUShort(kKeyEnterDelay, PadConfig::kDefaultEnterDelayMs);

  bool ok = true;
  for (size_t i = 0; i < PadConfig::kButtonCount; ++i) {
    if (!readSlot(prefs, i, loaded.buttons[i])) {
      ok = false;
      break;
    }
  }

  prefs.end();

  if (!ok) {
    padConfigSetDefaults(config);
    return false;
  }

  if (loaded.enterDelayMs < PadConfig::kMinEnterDelayMs) {
    loaded.enterDelayMs = PadConfig::kMinEnterDelayMs;
  }
  if (loaded.enterDelayMs > PadConfig::kMaxEnterDelayMs) {
    loaded.enterDelayMs = PadConfig::kMaxEnterDelayMs;
  }

  config = loaded;
  return true;
}

bool padConfigSave(const PadConfig& config) {
  Preferences prefs;
  if (!prefs.begin(kPrefsNamespace, false)) {
    return false;
  }

  prefs.putUInt(kKeyVersion, kConfigVersion);
  prefs.putUShort(kKeyEnterDelay, config.enterDelayMs);

  for (size_t i = 0; i < PadConfig::kButtonCount; ++i) {
    writeSlot(prefs, i, config.buttons[i]);
  }

  prefs.end();
  return true;
}

void padConfigClearStorage() {
  Preferences prefs;
  if (prefs.begin(kPrefsNamespace, false)) {
    prefs.clear();
    prefs.end();
  }
}

bool padConfigApplyPreset(ButtonSlotConfig& slot, const char* presetId) {
  const PresetEntry* preset = findPreset(presetId);
  if (preset == nullptr) {
    return false;
  }

  slot.mode = preset->mode;
  slot.hidKey = preset->hidKey;
  return true;
}

const char* padConfigPresetId(const ButtonSlotConfig& slot, size_t buttonIndex) {
  (void)buttonIndex;

  const PresetEntry* preset = findPresetForSlot(slot);
  if (preset != nullptr) {
    return preset->id;
  }

  if (slot.mode == ButtonMode::DictationHold) {
    return "dictation";
  }

  return "f14";
}

const char* padConfigButtonLabel(size_t buttonIndex, const ButtonSlotConfig& slot) {
  (void)buttonIndex;

  if (slot.mode == ButtonMode::DictationHold) {
    return "Dictation";
  }

  switch (slot.hidKey) {
    case KEY_F13:
      return "F13";
    case KEY_F14:
      return "F14";
    case KEY_F15:
      return "F15";
    case KEY_F16:
      return "F16";
    case KEY_F17:
      return "F17";
    case KEY_F18:
      return "F18";
    case KEY_F19:
      return "F19";
    case KEY_RETURN:
      return "Enter";
    case KEY_ESC:
      return "Esc";
    case KEY_TAB:
      return "Tab";
    case ' ':
      return "Space";
    default:
      return "Key";
  }
}

bool padConfigParseEnterDelayMs(const char* value, uint16_t& outMs) {
  if (value == nullptr || value[0] == '\0') {
    return false;
  }

  const int parsed = atoi(value);
  if (parsed < static_cast<int>(PadConfig::kMinEnterDelayMs) ||
      parsed > static_cast<int>(PadConfig::kMaxEnterDelayMs)) {
    return false;
  }

  outMs = static_cast<uint16_t>(parsed);
  return true;
}

#pragma once

struct ButtonEvent {
  bool pressed;
  bool released;
};

class ButtonDebouncer {
public:
  explicit ButtonDebouncer(unsigned long debounceDelayMs)
      : debounceDelayMs_(debounceDelayMs) {}

  ButtonEvent update(bool rawLevelHigh, unsigned long nowMs) {
    const bool rawPressed = !rawLevelHigh;
    ButtonEvent event{false, false};

    if (rawPressed != lastRawPressed_) {
      lastRawPressed_ = rawPressed;
      lastChangeMs_ = nowMs;
    }

    if (rawPressed != stablePressed_ &&
        nowMs - lastChangeMs_ >= debounceDelayMs_) {
      stablePressed_ = rawPressed;
      event.pressed = stablePressed_;
      event.released = !stablePressed_;
    }

    return event;
  }

  bool isPressed() const { return stablePressed_; }

private:
  unsigned long debounceDelayMs_;
  bool stablePressed_ = false;
  bool lastRawPressed_ = false;
  unsigned long lastChangeMs_ = 0;
};

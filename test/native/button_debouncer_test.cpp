#include <stdio.h>
#include <stdlib.h>

#include "ButtonDebouncer.h"

namespace {

void expect(bool condition, const char *message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    exit(1);
  }
}

void active_low_press_is_reported_after_debounce_delay() {
  ButtonDebouncer button(25);

  expect(!button.update(true, 0).pressed, "idle high should not press");
  expect(!button.update(false, 10).pressed, "early low should not press");

  ButtonEvent event = button.update(false, 35);
  expect(event.pressed, "stable low after debounce should press");
  expect(button.isPressed(), "button should be pressed after stable low");
}

void held_button_does_not_repeat_press_events() {
  ButtonDebouncer button(25);

  expect(!button.update(true, 0).pressed, "idle high should not press");
  expect(!button.update(false, 10).pressed, "early low should not press");
  expect(button.update(false, 40).pressed, "first stable low should press");
  expect(!button.update(false, 60).pressed, "held low should not repeat");
  expect(button.isPressed(), "held button should remain pressed");
}

void active_low_release_is_reported_after_debounce_delay() {
  ButtonDebouncer button(25);

  expect(!button.update(true, 0).pressed, "idle high should not press");
  expect(!button.update(false, 10).pressed, "early low should not press");
  expect(button.update(false, 40).pressed, "first stable low should press");
  expect(!button.update(true, 50).released, "early high should not release");

  ButtonEvent event = button.update(true, 80);
  expect(event.released, "stable high after debounce should release");
  expect(!button.isPressed(), "button should be released after stable high");
}

} // namespace

int main() {
  active_low_press_is_reported_after_debounce_delay();
  held_button_does_not_repeat_press_events();
  active_low_release_is_reported_after_debounce_delay();

  printf("button debouncer tests passed\n");
  return 0;
}

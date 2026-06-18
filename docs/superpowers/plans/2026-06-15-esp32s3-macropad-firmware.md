# ESP32S3 Macropad Firmware Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build PlatformIO firmware for a Seeed Studio XIAO ESP32S3 3-button BLE macropad with a D3/GPIO4 deep-sleep toggle.

**Architecture:** Keep button scanning/debounce logic in small reusable headers that can be native-tested on macOS. Keep board-specific BLE HID, pin setup, and ESP32 deep-sleep calls in `src/main.cpp`.

**Tech Stack:** PlatformIO, Arduino framework for `seeed_xiao_esp32s3`, ESP32 BLE Keyboard library, native C++ tests compiled with `clang++`.

---

### Task 1: Button Logic

**Files:**
- Create: `include/ButtonDebouncer.h`
- Create: `test/native/button_debouncer_test.cpp`

- [ ] **Step 1: Write failing native tests**

Create tests for active-low button debounce: no initial press, press after stable delay, release after stable delay, and no duplicate press events while held.

- [ ] **Step 2: Run test to verify it fails**

Run: `clang++ -std=c++17 -Iinclude test/native/button_debouncer_test.cpp -o /tmp/macropad_button_test && /tmp/macropad_button_test`

Expected: FAIL because `ButtonDebouncer.h` does not exist yet.

- [ ] **Step 3: Implement button debouncer**

Add a small header-only debouncer with a `ButtonEvent` result.

- [ ] **Step 4: Run test to verify it passes**

Run the same `clang++` command. Expected: PASS.

### Task 2: Firmware Project

**Files:**
- Create: `platformio.ini`
- Create: `src/main.cpp`
- Create: `README.md`

- [ ] **Step 1: Add PlatformIO config**

Set board to `seeed_xiao_esp32s3`, framework to Arduino, USB CDC enabled, and include ESP32 BLE Keyboard.

- [ ] **Step 2: Add firmware**

Use D0/D1/D2 for active-low buttons and D3/GPIO4 for the active-low sleep toggle. Send F13/F14/F15 over BLE so the laptop can remap the keys.

- [ ] **Step 3: Document wiring and flashing**

Document button wiring, toggle behavior, and the `pio run -t upload` command.

- [ ] **Step 4: Compile**

Run: `PLATFORMIO_CORE_DIR=.platformio pio run`

Expected: project compiles, or report dependency/download issues if the local environment cannot fetch packages.

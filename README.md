# 3-Key Macropad for vibe coding using a XIAO ESP32S3 from SEEED Studio 
<img width="500" alt="MACROPAD 4x5" src="https://github.com/user-attachments/assets/b583feb3-eba1-4f74-a50e-89c1899fa4a0" />

A three key macro pad that I created so that I can use it as a wireless toggle switch to record and transcribe my voice for vibe coding, taking notes, and basically interacting with my computer.

The Hardware used:
- Seeed Studio XIAO ESP32S3 (https://s.click.aliexpress.com/e/_c45cnpXL)
- BSI10 Slide Switch (https://s.click.aliexpress.com/e/_c4PVzYvb)
- 3x Switches of any kind. I used leftover Low Profile Switches from Kailh (https://s.click.aliexpress.com/e/_c44Gg2XR) 
- 3.7V 330mAh Lipo 502035 battery for charging (https://s.click.aliexpress.com/e/_c4STHO8h)

Notice: These links are affiliate links. It won't cost you anything more but it will support me a little bit for my projects.

3D Printed files (Includes in `/3dfiles`)
- Macropad Enclosure
- Keyplate for the switches
- Keycaps

## Quick start (average user)

### Pair once

1. Plug the pad into USB (or power it on).
2. On your Mac, open **System Settings → Bluetooth**.
3. Connect to **COMPUTAH Macropad**.
4. **LED:** blinks while searching for your Mac; **solid on** when connected.

### Daily use

| Control | What it does |
|---------|----------------|
| **D0** (left) | **Hold** to dictate (holds Option+Command), **release** when done — Enter is sent about 1 second later |
| **D1 / D2** | Tap like a normal key (defaults: F14 and F15 — map them in Keyboard Maestro, Shortcuts, etc.) |
| **D3** toggle | **Closed** (to GND) = deep sleep to save battery; **open** = wake |

### Change what buttons do (no code)

1. **Unplug** the pad (or power off).
2. **Hold D1 + D2** together while plugging in / powering on. Keep holding **3 seconds**.
3. LED **fast double-blink** = setup mode.
4. On phone or laptop, join Wi‑Fi **`COMPUTAH-Setup`** (open network).
5. Open **`http://1.1.1.1`** in a browser.
6. Pick presets for D0, D1, D2; adjust **Enter delay** for dictation if needed.
7. Tap **Save and restart** — the pad reboots into normal Bluetooth mode.

Sticker reminder: `Setup: hold D1+D2 at power-on → WiFi COMPUTAH-Setup → 1.1.1.1`

### Fix Bluetooth pairing

1. Mac: **System Settings → Bluetooth** → **Forget** COMPUTAH Macropad.
2. Unplug the pad, wait a few seconds, plug back in.
3. Pair again; wait for the LED to go solid.

If button settings seem wrong, enter setup mode and tap **Reset to defaults**, or re-flash firmware.

## Wiring

Use active-low switches with the ESP32 internal pullups:

```text
D0 / GPIO1 -> button -> GND
D1 / GPIO2 -> button -> GND
D2 / GPIO3 -> button -> GND

D3 / GPIO4 -> toggle switch -> GND
```

When the D3 toggle is closed to GND, the firmware releases keys, stops BLE, and enters deep sleep. Flip the toggle open again so D3 returns high and wakes the board.

Do not wire the toggle switch in series with the LiPo battery if you want USB charging to continue working.

## Default keymap

| Button | Default behavior |
|--------|------------------|
| D0 | Dictation — hold Option+Command, Enter ~1 s after release |
| D1 | F14 |
| D2 | F15 |

Change these in setup mode (Wi‑Fi) or map F-keys on the Mac with Keyboard Maestro, Karabiner-Elements, Raycast, etc.

## Build

I use PlatformIO in VSCode in order to build and flash the firmware on the device. You could use ArduinoIDE as well but I prefer PlatformIO.

```bash
pio run
```

If you see linker errors like `cannot find .../libd14/BLE/BLEDevice.cpp.o`, the build cache is stale (often after a PlatformIO or ESP32 platform upgrade). Clean and rebuild:

```bash
pio run -t clean && pio run
```

Optional: use the project-local PlatformIO core instead of `~/.platformio`:

```bash
PLATFORMIO_CORE_DIR=.platformio pio run
```

## Upload

Plug in the XIAO ESP32S3 over USB, then run:

```bash
pio run -t upload
```

If upload fails after wiring, open the **D3** sleep toggle first, then force bootloader mode:

1. Hold **BOOT (B)** on the board.
2. Tap **RESET (R)** once while holding BOOT.
3. Release BOOT and run `pio run -t upload` immediately.
4. Press **RESET** once after upload to run the new firmware.

If the port still does not appear, hold **BOOT**, unplug USB, plug back in, release BOOT, then upload.


## 3D Print Files
I've included the 3D Printing files in `/3dfiles`
I print them using a Bambulabs P1S in PLA. 
The Enclosure and the Keyplate can be printed at a 0.20mm (Standard) layer height with no supports.
The low profile keycaps however should be printed at a 0.08 (Extra Fine) Layer height.


## FAQ
### 1. Why not a nRF52840 instead of an ESP32s3?
It was what I had available and also slightly cheaper than the nRF52840 version from SEEED STUDIO. 

### 2. Like why would one need this?
I've seen macropads used for e-readers and ipads in this form factor but I thought if I added a camera hotshoe at the top then I could clip on a wireless mic that is attached to my computer so that I can talk to it. You can achieve the same without both of these things but I think it's pretty quirky and cool.

### 3. What does the other buttons do?
Honestly you can use a macro key program to actually input characters and control other things on your laptop.
One thing I did was to input "This is wrong, do it again, no mistakes + Enter" for the middle button whenever Claude makes a mistake. 

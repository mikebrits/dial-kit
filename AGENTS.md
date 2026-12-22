# Building and flashing a Dial Kit app

Start from the user's idea. Decide what one turn, a tap, a hold, idle time and a restart should do. Keep the user's other apps intact. Choose a lowercase app name and run commands from the repository root.

## 1. Inspect the environment

- Read [the app contract](kit/dial.h), [UI helpers](kit/ui.h) and [the small starter](apps/hello/app.cpp). Check `git status --short` for existing work.
- Check `arduino-cli version`, `arduino-cli core list`, `arduino-cli lib list`, Python 3.9+, CMake and C++17. If dependencies are missing, run `python3 dial.py setup`. It installs ESP32 4.0.0, LVGL 9.6.0, Arduino_GFX 1.7.0 and U8g2 2.36.19 in the Arduino environment. Builds use the repo's [LVGL configuration](config/lv_conf.h).
- Choose a template. Use `python3 dial.py new focus` for a standalone app or `python3 dial.py new focus --from rainbow` for a browser mirror. If the app exists, inspect it before editing. New refuses to overwrite it.
- Edit `apps/focus/app.cpp`. Keep headers and additional .cpp or .c assets under `apps/focus/src/`. Include them relative to the app. The Arduino sketch in `build/` is temporary.

## 2. Implement the interaction

- Set `app::name()` to a readable boot label. In `app::begin()`, create LVGL widgets once. In `app::step(const dial::Input &in)`, update state and refresh changed widgets. Avoid sleeps and blocking work. The hardware polls roughly every 5 ms.
- `in.clicks` is a signed batch, positive clockwise. Bound or wrap the full delta. `in.x` and `in.y` are valid while `in.down` is true. Track press edges, cancel a dragged hold and consume its release. Use unsigned `in.ms - started` so timers survive rollover. Use elapsed time instead of frame counts.
- Keep essential content inside a circle of radius 180 centred at (180, 180). Let the user see progress around their thumb during a hold. Check long labels and the curved edges in a screenshot.
- Use `dial::buzz()` on a transition, `dial::setBrightness(5..100)` for the backlight and `dial::dark()` followed by `dial::showFrame()` for a private screen change. The preview skips motor and brightness effects.
- Keep device-specific code in [board.cpp](kit/board.cpp). Give new hardware APIs a desktop implementation in [host.cpp](preview/host.cpp). For a web companion, follow [the USB protocol guide](docs/web.md). Keep secrets, local settings and flash dumps out of Git.

## 3. Check before flashing

```sh
python3 dial.py test
python3 dial.py snapshot focus
python3 dial.py preview focus
python3 dial.py build focus
```

Inspect `build/focus/screen.png`. The interactive preview runs the same LVGL widgets on the desktop. Exercise both directions, boundary values, quick taps, held contact, drag cancellation and reset as applicable. Stop the server with Ctrl+C. For agent sessions without a browser, use the screenshot plus native logic tests.

Add deterministic tests for the new app's rules. The built-in test command covers the bundled game and sync logic. For the browser transport run `python3 tests/mirror.py` on macOS or Linux. It creates a simulated dial on a pseudo-terminal and compares rendered frames. For shared runtime changes, compile all affected examples.

## 4. Install and verify

Only write hardware when the user has asked for or authorized it. A preview or a build leaves the installed app intact.

1. Run `python3 dial.py ports`. Identify the intended dial by its USB port and board information. If ambiguous, compare before and after connecting the dial. Never pick the first serial device automatically.
2. Close any process holding the port. For an existing Dial Kit device run `python3 dial.py flash focus --port PORT` with the actual port. The command builds and writes boot selection and app slot 0. It restarts the device and clears volatile state.
3. Check the exit status and esptool verification output. The firmware emits `HELLO <app name>` at 115200 baud after its first frame. A late serial connection can miss this line. If necessary, monitor during a restart. Check for repeated boots or display errors.
4. Report which app and port were used, what was tested and any hardware checks still outstanding. Distinguish a verified write from testing the screen, ring and vibration.

## Hardware and recovery

- The target is the Waveshare ESP32-S3-Knob-Touch-LCD-1.8, 16 MiB flash, 8 MiB OPI PSRAM. The board profile and flash offsets live in [dial.py](dial.py). The separate Bluetooth controller is outside this project.
- The ST77916 uses QSPI CS 14, clock 13, data 15–18, reset 21 and backlight 47. I²C uses SDA 11 and SCL 12. Touch is at 0x15 with interrupt 9 and reset 10. Haptics use 0x5A. The ring pulses arrive on 8 and 7. Preserve the two 60-line RGB565 DMA buffers and panel initialization.
- If no port appears, try a data cable, reconnect and list ports again. If the app prevents normal startup, where accessible hold BOOT, press and release RESET, release BOOT, then list ports again.
- For recovery on a matching board, use `python3 dial.py flash hello --port PORT --provision` after checking that the user wants the bootloader and partition layout replaced. Back up unfamiliar installations before provisioning. This writes the bootloader, partitions, boot selection and chosen app. Normal app switches use plain flash. Never use erase-all as a routine retry.

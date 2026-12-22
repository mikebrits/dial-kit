# Dial Kit

Make a little app for a physical dial. Give it a timer, a scorekeeper, a colour mixer or an idea of your own. Turn the ring, tap the round screen and feel a vibration when something happens. You can also control the same app from a browser over USB.

<p align="center">
  <img src="docs/hello.png" alt="Hello Dial counter and reset button" width="30%">
  &nbsp;&nbsp;&nbsp;
  <img src="docs/rainbow.png" alt="Rainbow Cat two-player counter" width="30%">
</p>

## Start with a coding agent

Open this repo in your coding agent and give it a brief like this one.

> Read AGENTS.md. Create a focus timer in apps/focus. Turn the dial to choose 1–60 minutes, tap to start or pause, and hold to reset. Show the remaining time with a shrinking ring and buzz once at zero. Test the timer, show me a screenshot and build the firmware. Leave the dial unchanged until I ask you to flash it.

Want a web interface too? Ask the agent to start from Rainbow Cat and mirror the timer over USB. Describe which actions the browser should control and which information should stay private.

**Hardware** · [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8) with a 360 × 360 screen, 16 MiB flash and 8 MiB OPI PSRAM. One app runs at a time. The kit targets the main ESP32-S3.

## Make an app yourself

Use Python 3.9+ and [Arduino CLI](https://arduino.github.io/arduino-cli/). The preview and screenshots also use CMake and C++17. On macOS with Homebrew and Xcode command line tools, run `brew install arduino-cli cmake python`. Development and USB tooling have been tested on macOS.

Run these commands in the repo. Setup installs pinned versions in your Arduino environment and can change versions used by other projects.

```sh
python3 dial.py setup
python3 dial.py new counter
python3 dial.py preview counter
```

Open the printed local URL. Scroll over the dial or press ← and →. Click **Reset**. Press Ctrl+C in the terminal to stop. Change `start` in `apps/counter/app.cpp` from 42 to 7, change the heading and preview again. No hardware is needed for this loop.

| Start with | Learn from it | Create your own copy |
| --- | --- | --- |
| [Hello Dial](apps/hello/app.cpp) | Read clicks, animate an arc, handle taps and buzz | `python3 dial.py new counter` |
| [Rainbow Cat](apps/rainbow/app.cpp) | Draw pixel art, switch players and sync with a browser | `python3 dial.py new scores --from rainbow` |
| [Blind Bookie](docs/blind-bookie.md) | Separate game logic, gestures, animation and private screens | `python3 dial.py new game --from bookie` |

## Flash your app

```sh
python3 dial.py snapshot counter
python3 dial.py build counter
python3 dial.py ports
```

Inspect `build/counter/screen.png`. Plug the dial in with a USB data cable and run `ports` again. Replace `PORT` below with the new serial port. Close any serial monitor or USB mirror.

```sh
python3 dial.py flash counter --port PORT
```

**Flash builds the selected app, replaces the running app and restarts the dial.** Keep power connected through verification. To switch apps, run the same command with another app name. A dial already running Dial Kit is ready for this command.

On a matching board with a different partition layout, back up anything you want to keep first. Use `flash counter --port PORT --provision` to also write the bootloader and partition table. See [hardware and recovery](AGENTS.md#hardware-and-recovery).

## Mirror the dial in a browser

```sh
python3 dial.py flash rainbow --port PORT
python3 dial.py mirror rainbow --port PORT
```

Open the printed URL. Turn the physical ring and watch the browser count change. Tap the cat in the browser to switch players on the dial. The device owns both scores. The laptop serves the page on localhost, with no Wi-Fi setup.

Use `python3 dial.py preview rainbow` to try the same interface without a dial. See [how to add USB sync to your own app](docs/web.md).

## For contributors

Read [AGENTS.md](AGENTS.md) for the app contract, tests, flash checks and pin map. Run `python3 dial.py --help` to list commands. Original code is [MIT licensed](LICENSE). [Third-party credits](licenses/README.md) cover fonts, emoji and display code.

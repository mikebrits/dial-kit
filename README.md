# Dial Kit

Build a small offline app for the [Waveshare ESP32-S3-Knob-Touch-LCD-1.8](https://www.waveshare.com/wiki/ESP32-S3-Knob-Touch-LCD-1.8). The dial has a 360 × 360 round touchscreen, a rotary ring and a vibration motor. One app runs at a time.

<p align="center">
  <img src="docs/hello.png" alt="Hello Dial counter at 42" width="22%">
  <img src="docs/bookie.png" alt="Blind Bookie odds editor" width="22%">
  <img src="docs/finish.png" alt="Locked finish order" width="22%">
  <img src="docs/payouts.png" alt="Chip payouts" width="22%">
</p>

**Just got the dial?** Plug it into USB power and play [Blind Bookie](#play-blind-bookie). No account, phone or Wi-Fi needed. You can experiment with [Hello Dial](apps/hello/app.cpp) on your computer while the game stays on the device.

## Play Blind Bookie

One bookie, three racers and 16 chips. Pick a challenge with a clear finishing order. Assign 🦊 A, 🐸 B and 🐰 C clockwise from the bookie's left.

1. **Set odds privately.** Tap a player and turn the ring. Each click changes their first prize by one chip (0.2×), wrapping from 8 to 2. The other offers rebalance. Hold **Lock odds** for 0.8 seconds until the gold ring fills. Wait for **Odds locked** before showing the screen.
2. **Enter the result.** After the challenge, tap the second or third row to move that player up one place. The medals stay put. Tap **Reveal**.
3. **Pay out.** First receives their first prize. Second receives 10 minus their own first prize. Third gets zero. The bookie keeps the rest. Tap a lower row to correct a mistake. Hold **Next round** to start over.

The bottom actions work all the way down to the rim. The first two screens sleep after five idle minutes. Tap to wake. Payouts stay lit. Powering off clears the round.

## Make your first app

Use Python 3.9+, [Arduino CLI](https://arduino.github.io/arduino-cli/) and a USB data cable. The optional preview needs CMake and a C++17 toolchain with `cc` and `c++`. The commands below were developed on macOS. On a Mac with Homebrew and the Xcode command line tools, run `brew install arduino-cli cmake python`.

Open a terminal in this folder. The first command installs the pinned board package and libraries into your Arduino environment. It can change installed versions. The build uses [its own LVGL configuration](config/lv_conf.h).

```sh
python3 dial.py setup
python3 dial.py new counter
python3 dial.py preview counter
```

Open the local URL printed in the terminal. Turn with the arrow keys, or scroll over the dial. Click **Reset**. Stop the preview with Ctrl+C. In `apps/counter/app.cpp`, change `start` from 42 to 7, change the heading and run the preview again. The preview runs your C++ and LVGL drawing code. It skips the motor and brightness changes.

### Put it on the dial

```sh
python3 dial.py ports
python3 dial.py flash counter --port PORT
```

Replace `PORT` with the serial port that appears when you plug in the dial. Close serial monitors first. **Flash replaces the current app and restarts the dial.** Keep the cable connected through verification. Use this on a Dial Kit device with the matching partition layout. To compile without touching USB, run `python3 dial.py build counter`.

### Bring back Blind Bookie

```sh
python3 dial.py restore --port PORT
```

This rebuilds the included game and writes the bootloader, partition table, boot selection and game to the ESP32-S3. It restores the game supplied here. Original factory software, saved rounds and settings are outside its scope. The command can also provision the same model with 16 MiB flash and 8 MiB OPI PSRAM. Back up any existing firmware and data you want to keep before replacing a different installation.

If no port appears, check the data cable, reconnect and run `ports` again. If an app prevents normal startup, use the board's BOOT and RESET controls where accessible. Hold BOOT, press and release RESET, then release BOOT and check the port again. After a successful write, reconnect power if the dial stays in download mode.

## Where to go next

| File | What to change |
| --- | --- |
| [Hello Dial](apps/hello/app.cpp) | A counter with a progress arc, tap target and haptic feedback |
| [App interface](kit/dial.h) | Input samples, brightness, vibration and screen updates |
| [UI helpers](kit/ui.h) | Centred labels, buttons and animated arcs |
| [Board driver](kit/board.cpp) | Display, touch, encoder polling and backlight |
| [Blind Bookie](apps/bookie/src/bookie) | Separate game rules, gesture handling and animated views |
| [Developer notes](AGENTS.md) | Adding files, testing changes and board pins |

`python3 dial.py test` runs the game and touch tests on your computer with a C++17 compiler. The example apps are `hello` and `bookie`. For a game preview run `python3 dial.py preview bookie`.

Original code is [MIT licensed](LICENSE). See [credits and third-party licenses](licenses/README.md) for the icons, fonts and display code.

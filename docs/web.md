# A browser companion for your dial

The computer serves a page at a temporary `127.0.0.1` address. Open the URL printed by the command in one tab. No Wi-Fi credentials or cloud services are involved. The USB bridge uses POSIX serial ports on macOS and Linux.

| Command | Where the app state lives | What you can try |
| --- | --- | --- |
| `python3 dial.py preview rainbow` | Desktop process | Exercise the UI without a board |
| `python3 dial.py mirror rainbow --port PORT` | Dial running Rainbow Cat | Use the physical ring and browser together |

## Try the round trip

1. Run `python3 dial.py ports` and substitute the dial's port for `PORT`. If it is running a different app, install the example with `python3 dial.py flash rainbow --port PORT`. This replaces the running app.
2. Start the mirror. Turn the dial three clicks clockwise. Player 1 should show 3 in both places.
3. Click the cat in the browser. The dial should switch to Player 2. Use the arrow keys to score, then tap the physical cat to return to Player 1. Its 3 should still be there.
4. Click Reset. Only the active score clears. Stop the mirror with Ctrl+C before uploading new firmware. Scores live in RAM and reset on power loss.

## How it works

```text
browser clicks / taps   →  local Python server  →  USB  →  app on dial
physical ring / touch                                   →  same model
browser canvas          ←  desktop LVGL renderer ←  USB  ←  state snapshot
```

The device processes physical actions first. The browser sends changes and gets back the current state. The same C++ drawing code renders both screens. USB carries small messages instead of screenshots. The browser canvas receives 360 × 360 RGB565 frames from the local renderer.

The [browser](../preview/index.html) sends timing, touch and turn samples to the local server. The [USB bridge](../preview/usb.py) turns a new press into one tap. Each browser frame asks the dial for a snapshot. This example supports taps and turns. For a continuous drag or long hold, extend the protocol with press, move and release events and cancellation on disconnect.

### Wire format

One printable ASCII line per message, 115200 baud. The host sends LF. The device can reply with CRLF. Keep messages within 95 bytes before the line ending. Every example below is one line.

| Direction | Message | Meaning |
| --- | --- | --- |
| Browser → dial | `DK1 cat 0 -1 -1` | Read current state without changing it |
| Browser → dial | `DK1 cat 3 -1 -1` | Add three clicks to the active player |
| Browser → dial | `DK1 cat 0 180 80` | Tap the cat |
| Dial → browser | `DK1 cat 1 3 0` | Player index 1 is active, scores are 3 and 0 |

The host sends a neutral request when it connects. It checks the response prefix and stops on timeout. A dropped reply can follow a successful change, so the bridge never retries a turn automatically. Restart the command to read the current state again. If connection fails, check the app, port, data cable and any other serial clients.

## Add it to your app

1. Run `python3 dial.py new scores --from rainbow`. Give `apps/scores/protocol.txt` a short unique lowercase identifier. Use the same identifier in the model's request parser, response formatter and snapshot parser. Change it whenever the format changes.
2. Adapt [the model](../apps/rainbow/src/model.h). Keep physical and remote actions in one function. Validate inputs before applying them. Only serialize fields that should appear on the computer. A zero-click request at (-1, -1) must be read-only.
3. In [app.cpp](../apps/rainbow/app.cpp), call `dial::pollLink(model)` once per step. The [line reader](../kit/link.h) discards oversized or malformed lines. Draw from the model with one refresh function. Implement `app::mirror(const char *)` to validate and draw a snapshot on the desktop. Keep motor effects and other side effects out of snapshot rendering.
4. Extend [the model tests](../tests/link.cpp) and adapt [the simulated device test](../tests/mirror.py) for your protocol. Then preview, build, flash and mirror using your app name. Browser layout and input handling live in [index.html](../preview/index.html).

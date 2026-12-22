# Blind Bookie

An example of separating [game rules](../apps/bookie/src/bookie/game.h), [gestures](../apps/bookie/src/bookie/input.h) and [drawing](../apps/bookie/src/bookie/view.cpp). Run `python3 dial.py preview bookie` to try it.

<img src="bookie.png" width="29%" alt="Odds"> <img src="finish.png" width="29%" alt="Result"> <img src="payouts.png" width="29%" alt="Payouts">

One bookie, three racers and 16 chips. Pick a challenge with a clear finishing order. Assign 🦊 A, 🐸 B and 🐰 C clockwise from the bookie's left.

1. **Set odds privately.** Tap a player and turn the ring. Each click changes their first prize by one chip (0.2×), wrapping from 8 to 2. The other offers rebalance. Hold **Lock odds** for 0.8 seconds until the gold ring fills. Wait for **Odds locked** before showing the screen.
2. **Enter the result.** After the challenge, tap the second or third row to move that player up one place. The medals stay put. Tap **Reveal**.
3. **Pay out.** First receives their first prize. Second receives 10 minus their own first prize. Third gets zero. The bookie keeps the rest. Tap a lower row to correct a mistake. Hold **Next round** to start over.

The bottom actions work all the way down to the rim. The first two screens sleep after five idle minutes. Tap to wake. Payouts stay lit. Powering off clears the round.

To reinstall the example, run `python3 dial.py flash bookie --port PORT` on a provisioned dial. The original `restore --port PORT` shortcut also rewrites the bootloader and partition table.

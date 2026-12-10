# ESC spin test (no encoders)

Goal: does each motor spin, which way, from what throttle, and do the SimonK ESCs reverse?
Sketch: `esc_spin_test/esc_spin_test.ino`. Built on the 2026-11-17 sketch that moved
the knee (`~/esc_spin/esc_spin.ino`): stop = 1000 us, ~4 s to arm, throttle held long enough.

Why the earlier bench code likely didn't move it: pulses that are too short (the Uno sends a
signal only every 20 ms, and a sensorless ESC needs a few hundred ms to start a motor), too
little throttle, or no time to arm.

## What we know going in (2026-12-03)
- Same actuator on all three joints: 15:1. Knee 18:1 including the belt. A 300 ms pulse at low
  throttle should swing a joint roughly 10-30 deg.
- The abduction motor spins the opposite way to the hip and knee.
- Stock SimonK is forward-only, so each joint should move only ONE way. That's expected.
- The code that moved the knee on 2026-11-17 used stop = 1000 us and up to 1300 us.

## Safety
- One ESC powered and signaled at a time. Knee first (most travel), then hip, then abduction.
- Pulses (`p`, 300 ms default) go back to stop by themselves. Caps: all joints up to 1450 us (+450). Time: knee/hip up to
  3 s, abduction up to 1 s (default pulse 200 ms; `r` on abduction auto-stops after 1 s).
- Run mode (`r`) holds throttle until you type anything else. Abduction stops by itself after
  1 s and knee after 5 s, but the hip does NOT stop by itself.
- Leg clamped, joints centered by hand, nothing in the swing path, safety glasses, a hand on
  the power connector. `s` + Enter or pulling power stops everything.

## Wiring (all power OFF)
| ESC signal cable | Uno |
|---|---|
| Signal, abduction | pin 10 |
| Signal, hip | pin 9 |
| Signal, knee | pin 6 (was 11 until 2026-12-08) |
| Ground (black/brown), all three | GND |
| Red (5 V), all three | not connected, taped back |

Unplug the power leads of the hip and abduction ESCs. Only the knee ESC gets power at first.

## Steps
1. Open `esc_spin_test/esc_spin_test.ino` in the Arduino IDE and upload it (Board: Arduino Uno). Serial Monitor: 115200 baud, Newline.
2. Type `use k`. Then turn the knee ESC's power ON. Wait for beeps + the arming tune.
3. Type `p 100` (1100 us; stock SimonK does nothing at or below 1060 us). Watch the knee.
   Nothing? `p 125`, `p 150` ... (+25 each time, up to `p 450`). Or try `r` the same way. Stop at the first value that moves it.
4. If it moves too far, shorten the pulse (e.g. `p 150 150`). If it only twitches, lengthen it (e.g. `p 150 500`).
5. Write down the results. Power OFF, re-center the knee by hand.
6. Hip: plug in the hip ESC power, `use h`, repeat 2-5. Then abduction: `use a`.

Normal things that are NOT problems:
- After `use h`, the knee ESC loses its signal and about 1 s later beeps twice and disarms.
- Reopening the Serial Monitor restarts the Uno: the ESC disarms. Type `use ...` again.
- A pulse sent before the arming tune does nothing.
- The hip may drop a little under the leg's weight after a pulse (the ESC doesn't hold).

## Do they reverse?
Don't test this with a 1500 us signal. Stock SimonK (`tgy.asm`: `RC_PULS_REVERSE = 0`) is
forward-only, and one that sees 1460 us or more at power-up enters throttle calibration and
can save a wrong range to its memory. Reverse needs the ESC reflashed with
`RC_PULS_REVERSE = 1` (compile-time option). Ask whoever flashed the ESCs which build they used.
Swapping two of the three motor wires flips the direction permanently, not on command.

## Results
| Joint | Arms at 1000 (Y/N) | Start value (p ...) | Pulse ms | Direction | Smooth / twitch / stutter / buzz |
|---|---|---|---|---|---|
| Knee | Y | none (up to +400 us, 3 s) | | | no movement, cause unknown |
| Hip (signal on pin 11, `use k`) | Y | spins with `r`, value TBD | continuous | TBD | spins |
| Abduction | | | | | |

Also: does the joint hold its position when stopped, or fall under the leg's weight?

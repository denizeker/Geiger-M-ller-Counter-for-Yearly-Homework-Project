# Arduino Geiger Counter

A Geiger counter firmware for Arduino Uno using an LM393-based pulse detector, 16×2 LCD, and passive buzzer. Displays CPS, CPM, and total counts with a 60-second rolling average.

---

## Hardware

| Component | Detail |
|---|---|
| Microcontroller | Arduino Uno |
| Pulse input | LM393 comparator module |
| Display | 16×2 LCD (HD44780 compatible) |
| Buzzer | Passive buzzer |
| Reset button | Momentary push button, wired to GND |

---

## Pin Connections

| Pin | Function |
|---|---|
| D2 | Pulse input from LM393 (interrupt) |
| D3 | Buzzer |
| D4 | Reset button (other leg to GND) |
| D7 | LCD RS |
| D8 | LCD EN |
| D9 | LCD D4 |
| D10 | LCD D5 |
| D11 | LCD D6 |
| D12 | LCD D7 |

No external resistor is needed for the reset button — the internal pull-up on D4 is enabled in firmware.

---

## LCD Display

```
CPM:142
S:2     T:8541
```

| Field | Meaning |
|---|---|
| CPM | Counts per minute (60-second rolling average; extrapolated during the first 60 seconds) |
| S | Counts per second (last full second) |
| T | Total counts since startup or last reset. Shown as a raw number below 100,000, then in K (thousands) or M (millions) |

---

## Buzzer

Each detected pulse triggers a 6 ms click at 4 kHz. A mandatory 4 ms silent gap between clicks ensures rapid pulses sound like distinct clicks rather than a continuous tone. Up to 5 clicks can be queued at once; excess pulses above that are silently dropped to prevent the buzzer from falling too far behind.

---

## Reset Button

Press the button on D4 to clear all counts and restart data collection from zero. The display briefly shows `** RESET **`, then returns to normal. A `--- RESET ---` marker is also printed to the Serial Monitor.

---

## Serial Monitor

Connect at **115200 baud**. One line is printed per second:

```
CPS: 2 | CPM: 142 | Total counts: 8541
```

---

## Dependencies

- **LiquidCrystal** — built into the Arduino IDE, no installation required

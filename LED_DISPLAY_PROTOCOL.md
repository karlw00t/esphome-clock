this is AI slop, might be useful, but don't trust this file

# LED Display Protocol

Reverse-engineered from logic analyser captures of a custom LED clock display.
All values derived empirically — gaps in knowledge are noted explicitly.

---

## Physical Display

A 4-digit, 7-segment LED clock display with the following indicators:

| Element | Description |
|---|---|
| pos1–pos4 | Four 7-segment digit positions (left to right) |
| colon_top | Upper colon dot between pos2 and pos3 |
| colon_bot | Lower colon dot between pos2 and pos3 |
| PM | PM indicator (associated with pos1) |

---

## Electrical Interface

Two signals:

| Signal | Description |
|---|---|
| CLK | Clock — data is sampled on the **rising edge** |
| DATA | Serial data |

---

## Frame Structure

The display is **multiplexed** — each digit position is updated in a separate frame.
All four positions are sent in sequence before repeating.

### Frame format: 18 bits, MSB first

```
Bit(s)   Width   Description
-------  ------  -----------
0        1       Always 1 (purpose unknown — possibly a start bit)
1–3      3       Position address (see Address Encoding below)
4–9      6       Always 0 (reserved / padding)
10       1       DP (decimal point) — maps to a display indicator (see DP Mapping)
11–17    7       Segment data (see Segment Encoding below)
```

### Timing

| Parameter | Value |
|---|---|
| Clock period (intra-frame) | ~2.75 µs |
| Inter-frame gap | ~433 µs |
| Frame refresh cycle (all 4 positions) | ~1.92 ms |
| Refresh rate | ~520 Hz per digit |

---

## Address Encoding

Bits 1–3 identify which digit position the frame updates.
Bit 0 is always 1 in all observed frames.

| Bits [0–3] | Position |
|---|---|
| `1110` | pos1 (leftmost) |
| `1101` | pos2 |
| `1011` | pos3 |
| `1111` | pos4 (rightmost) |

The encoding of bits 1–3 does not follow a simple binary or one-hot scheme.
The raw bit patterns above should be used directly.

---

## DP Bit Mapping (bit 10)

Each frame carries one DP (decimal point) bit that does not drive a digit decimal point,
but instead controls a display indicator depending on the position:

| Position | DP bit maps to |
|---|---|
| pos1 | PM indicator (1 = PM, 0 = AM) |
| pos2 | colon_top (1 = on, 0 = off) |
| pos3 | colon_bot (1 = on, 0 = off) |
| pos4 | Not mapped to any visible indicator (always 0 in all observed captures) |

colon_top and colon_bot are **independently controlled**.

---

## Segment Encoding (bits 11–17)

7 bits encode the segments of the digit. Bit order within the frame (MSB to LSB):

```
Bit 11 = segment g
Bit 12 = segment c
Bit 13 = segment b
Bit 14 = segment a
Bit 15 = segment f
Bit 16 = segment d
Bit 17 = segment e
```

> **Note:** The mapping of segment labels (a–g) to physical LED positions on this
> display has not been independently verified against the hardware wiring.
> The labels above are derived analytically and may not match standard
> 7-segment convention. The digit lookup table below is empirically verified.

### Digit Lookup Table

Bits 11–17 as a 7-bit string (bit 11 = MSB):

| Bits [11–17] | Digit |
|---|---|
| `0111111` | 0 |
| `0110000` | 1 |
| `1011011` | 2 |
| `1110100` | 3 |
| `1111001` | 4 |
| `1101101` | 5 |
| `1101111` | 6 |
| `0111000` | 7 |
| `1111111` | 8 |
| `1111101` | 9 |

---

## Known Gaps

| Item | Status |
|---|---|
| Bit 0 purpose | Always 1 — possibly a start bit or framing marker. Purpose unknown. |
| Bits 4–9 | Always 0 in all captures. Purpose unknown — reserved or padding. |
| pos4 DP bit | Always 0. Not mapped to any observed display element. |
| Brightness control | The display is believed to support brightness levels. The encoding has not been observed or decoded. |
| 4-bit frames | Not observed in correctly-wired captures. Believed to be an artefact of swapped CLK/DATA lines in early captures. |

---

## Example Frame: pos2 showing digit `2` with colon on

```
Bit:    0  1  2  3  4  5  6  7  8  9  10  11  12  13  14  15  16  17
Value:  1  1  0  1  0  0  0  0  0  0   1   1   0   1   1   0   1   1
        ^  [addr=pos2 ]  [  reserved  ] ^   [    segments: '2'       ]
        |                               |
        start?                          colon_top ON
```

Raw: `110100000011011011`

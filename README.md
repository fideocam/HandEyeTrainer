# Hand-eye coordination trainer (Arduino + RC522)

This project lights one LED at a time next to RFID readers; you move a tag onto the lit reader within the time window. See `HandEyeTrainer/HandEyeTrainer.ino` for firmware.

## Parts

| Item | Notes |
|------|--------|
| Arduino board | Uno/Nano for up to ~5 readers; Mega for more |
| 3–N × MFRC522 modules | 13.56 MHz, SPI interface |
| N × LED | Match number of readers; colour is your choice |
| N × resistor | ~220 Ω (for standard 5 V / red–green LEDs; adjust for brightness and LED type) |
| Breadboard / perfboard / custom PCB | For tidy wiring |
| Jumper wires | Short runs reduce SPI noise |
| 13.56 MHz RFID tags/cards | ISO14443A (MIFARE Classic etc.), same as RC522 expects |
| Stable 5 V supply | See power notes below |

Optional: enclosure, diffusers for LEDs, rubber feet.

## How the wiring works

All RC522 modules share one **SPI bus** on the Arduino:

- **SCK**, **MOSI**, **MISO** — same three pins on every module (parallel).
- **SS** (chip select, often labelled **SDA** on the module) — **one unique pin per reader** so only one talks at a time.
- **RST** — **one unique pin per reader** (library resets each chip independently).

Each reader also has a **3.3 V** and **GND** connection. **Do not** feed 5 V to the RC522’s 3.3 V logic pins; many boards include a small regulator so **5 V → VCC** on the module is common, but check your module’s silkscreen (use **3.3 V** from the Arduino if the board expects it).

Each **LED** uses its own Arduino pin through a resistor: **Arduino pin → resistor → LED anode (+)**, LED **cathode (−) → GND**.

## Wiring steps

1. **Ground** — Connect **GND** on the Arduino to a common ground rail; connect every RC522 **GND** and every LED cathode (via their current path) to that same ground.
2. **SPI bus** — Connect **SCK**, **MOSI**, **MISO** from the Arduino to **every** RC522 (same three nets). On classic Uno/Nano: **SCK = 13**, **MISO = 12**, **MOSI = 11** (verify against your board’s SPI pins if you use a different Arduino).
3. **Per reader** — For reader `i`, connect a **unique** **SS** and **RST** to the pins defined in the sketch (`SS_PINS[i]`, `RST_PINS[i]`). Connect **power** to each module per its datasheet (often **5 V** or **3.3 V** and **GND**).
4. **LEDs** — Wire each LED + resistor from the matching `LED_PINS[i]` to GND. Keep LED pins disjoint from SPI and RC522 control pins.
5. **Double-check** — No two readers may share the same **SS** or **RST**. After power-on, open the Serial Monitor (115200 baud) and confirm the firmware starts without SPI errors.

## Power and reliability

- Each RC522 can draw on the order of **tens of mA** when active; many modules in parallel load the Arduino’s **5 V / 3.3 V** regulators. For several readers, prefer a **solid external 5 V supply** with its **GND** tied to the Arduino **GND**, and short, thick runs for supply and ground.
- Long jumper webs add **capacitance and noise** on SPI; keep wires short, use a ground plane on a PCB if possible, and add **100 nF decoupling** near each module’s power pins if you see flaky reads.
- The **MFRC522** antenna should sit away from large metal surfaces; follow the module’s placement notes for read range.

## Maximum number of RFID readers

The limit is mostly **GPIO count** (each reader needs **SS + RST + one LED pin** = **3 pins**). The **SPI bus** uses **three shared lines** (SCK, MISO, MOSI) once for the whole stack.

### Arduino Uno / Nano (ATmega328P)

| Resource | Count |
|----------|--------|
| Digital I/O (including A0–A5 as digital) | 20 |
| Used by SPI (11, 12, 13) | 3 |
| Often reserved for USB Serial (0, 1) | 2 |
| **Remaining for SS + RST + LED** | **15** |

\[
\text{Max readers} = \left\lfloor \frac{15}{3} \right\rfloor = \mathbf{5}
\]

So with **Serial debugging** on pins 0 and 1, an Uno/Nano can drive **at most five** reader+LED channels in this design.

If you **do not** use hardware Serial on 0/1, you gain 2 pins → 17 free → \(\lfloor 17/3 \rfloor = 5\) readers still (not enough for a sixth full channel).

### Arduino Mega 2560

| Resource | Count |
|----------|--------|
| Digital I/O (including analog pins as digital) | 70 |
| SPI (50, 51, 52, 53) | 4 |
| Serial0 (0, 1) | 2 |
| **Remaining** | **64** |

\[
\text{Max readers (GPIO only)} = \left\lfloor \frac{64}{3} \right\rfloor = \mathbf{21}
\]

So **by pin count alone**, a Mega can support **up to 21** reader+LED pairs.

### Practical cap (why not always 21 on a Mega)

Higher counts stress **SPI bus loading**, **supply current**, **wiring length**, and **how fast** you can poll readers in software. For a robust build, treating **~8–12 readers** as a comfortable upper bound without buffers or a custom layout is reasonable unless you have measured margins. The **GPIO maximum** is still **21** for this pin budget.

## Default pin map in the sketch (4 readers, Uno-style)

The example in `HandEyeTrainer.ino` sets **`#define NUM_READERS 4`**. Change that value and edit **`SS_PINS`**, **`RST_PINS`**, and **`LED_PINS`** so each array has exactly **`NUM_READERS`** entries.

| Reader | SS | RST | LED |
|--------|-----|-----|-----|
| 0 | 10 | 9 | A0 |
| 1 | 8 | 7 | A1 |
| 2 | 6 | 5 | A2 |
| 3 | 4 | 3 | A3 |

SPI: **11 = MOSI**, **12 = MISO**, **13 = SCK** (Uno/Nano).

## Software

1. Install the **MFRC522** library (Arduino Library Manager).
2. Open `HandEyeTrainer/HandEyeTrainer.ino`.
3. Set **`NUM_READERS`** and pin arrays to match your wiring.
4. Upload and open Serial Monitor at **115200** baud.

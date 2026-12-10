# VEH — Vehicle Access Control Node

Gate controller for the vehicle entrance of a residential community, built on an **STM32F103C8T6 (Blue Pill)**.
A car stops on a limit switch, identifies itself with an RFID card (resident or visitor) or with a push-button (delivery or emergency), and the barrier (SG90 servo) opens if the user is allowed at the current hour. The barrier stays open while the car is on the switch and closes 15 s after the switch is released.

Everything runs locally: there is no gateway, no OLED display and no hardware real-time clock.

https://github.com/user-attachments/assets/8e96a1ee-1517-4198-9ddd-b37a2266cd5a

Team: **ALEXIS** (`Access/`, `Common/`), **IVAN** (`Barrier/`, `Core/`, `VEH.ioc`), **LUISA** (`Interface/`).

| Document | Content |
|---|---|
| `Docs/VEH_Requirements_v5.md` | Requirements (v5) with acceptance criteria and review tracking |
| `Docs/VEH_Variables_and_Architecture_v5.md` | Naming rules, shared types and constants, variables per module, folders, state machine, main loop |
| `Docs/VEH_Inputs_and_Outputs_v5.md` | Pins, wiring, software inputs/outputs per module, event-to-output map |
| `Docs/VEH_Conexiones.md` | Wiring guide in Spanish (pin by pin) |
| `LEEME.md` | Step-by-step guide in Spanish |

---

## 1. How it works

1. **Vehicle detection.** The car presses the limit switch (PA8). While it is pressed, a vehicle is in front of the barrier.
2. **Identification** (only while a vehicle is present and the barrier is closed):
   - **RFID card** (RC522): the card stores whether it belongs to a **resident** or a **visitor**.
   - **DELIVERY button** (PB8) or **EMERGENCY button** (PB14).
3. **Decision** using the hour of the **software clock**:

   | User | Allowed |
   |---|---|
   | Resident | Always |
   | Emergency | Always |
   | Visitor | 07:00 – 21:59 |
   | Delivery | 08:00 – 17:59 |
   | Unrecorded card | Never |

   After **3 consecutive rejections** the node enters a **30 s lockout**: visitors, delivery and unrecorded cards are rejected; residents and emergency vehicles still pass.
4. **Authorized:** the servo opens and stays open while the switch is pressed.
5. **Closing:** 15 s after the switch is released the servo closes. If the switch is pressed again before that, the countdown is cancelled.
6. Cards and buttons with no vehicle, or with the barrier already open, are ignored. A card left on the reader is evaluated once when a vehicle arrives; it does not trigger repeated decisions.

**LEDs:** green = barrier open · red = barrier closed (blinks 2 s on rejection) · yellow = vehicle waiting (blinks during lockout).

---

## 2. Hardware

| Part | Notes |
|---|---|
| Blue Pill STM32F103C8T6 + ST-LINK V2 | ST-LINK powers the board (3.3 V) and programs it via SWD |
| SG90 servo | 5 V from a breadboard power module (recommended) or the ST-LINK 5 V pin; common GND |
| RC522 RFID reader + MIFARE Classic 1K cards | 3.3 V only. Our module reports version `0x82` (clone) |
| Limit switch 3A 250VAC | COM → GND, NO → PA8 |
| 2 push-buttons | Delivery → PB8, Emergency → PB14 |
| 3 LEDs + 220 Ω resistors | Green PB0, red PB1, yellow PB10 |
| Optional | Buzzer on PB11, USB-Serial TTL on PA2/PA3, potentiometer on PA1 |

Full pin table and wiring: `Docs/VEH_Inputs_and_Outputs_v5.md` (section 1).

**Pins not used on our board:** PA4–PA7 and PB12 do not work (cold solder joints) and PB15 is shorted to PA8. That is why the RC522 uses SPI1 remapped to PB3–PB5 with chip select on PB6, and the delivery button uses PB8.

---

## 3. Build, flash and monitor

Requirements: `arm-none-eabi-gcc`, CMake, Ninja, OpenOCD (Ubuntu + VS Code).

```bash
cmake --preset Debug            # first time, or after deleting build/
cmake --build --preset Debug
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/Debug/VEH.elf verify reset exit"
```

**Live monitor** (reads the board RAM through the ST-LINK while the program runs; no serial adapter needed):

```bash
python3 Tools/monitor.py        # Ctrl+C to exit; close it before flashing again
```

It prints a block every time something changes: vehicle detected, barrier state and servo pulse, software clock, last decision and reason, lockout, button counters and raw pin levels, RC522 status, cards read and whether a card is on the reader.

**PC tests** (no board):

```bash
cd Tests && make
```

Expected: `TODO OK` in `test_access`, `test_card`, `test_clock`, `test_clock (con potenciometro)` and `test_system`.

---

## 4. Configuration (`Common/veh_config.h`)

| Constant | Default | Meaning |
|---|---|---|
| `CLOCK_START_HOUR` / `CLOCK_START_MINUTE` | 8 / 0 | Time at power-on or reset |
| `CLOCK_SPEED` | 1 | 1 = real time; 60 = one hour per real minute; 360 = full day in 4 min |
| `CLOCK_USE_POT` | 0 | 1 = turning the potentiometer (PA1) also sets the hour |
| `VISITOR_START_HOUR` / `VISITOR_END_HOUR` | 7 / 22 | Visitor window (end hour excluded) |
| `DELIVERY_START_HOUR` / `DELIVERY_END_HOUR` | 8 / 18 | Delivery window (end hour excluded) |
| `CLOSE_DELAY_MS` | 15000 | Closing delay after the switch is released |
| `MAX_CONSECUTIVE_REJECTS` / `LOCKOUT_MS` | 3 / 30000 | Lockout rule |

Servo positions are in `Barrier/servo.h`: `SERVO_US_CLOSED 1000`, `SERVO_US_OPEN 2000`. Rebuild and flash after any change.

---

## 5. Recording cards

Cards are MIFARE Classic 1K. The user type is written to **block 4**: bytes 0–2 = `VEH`, byte 3 = `R` (resident) or `V` (visitor). The factory key (`FF FF FF FF FF FF`) is used and keys are not changed, so cards can be rewritten.

1. Hold **DELIVERY** (records RESIDENT) or **EMERGENCY** (records VISITOR) and press **reset** on the Blue Pill; release the button.
2. Green and yellow LEDs alternate: place the card on the reader and keep it still.
3. Green steady 2 s = recorded. Red fast blink 2 s = error (repeat).
4. Check it with the monitor: remove the card, place it again → `ultima: RESIDENTE` / `VISITANTE`.

With the optional USB-Serial adapter, the keys `r`, `v`, `b` (erase), `x` (cancel) and `h` (help) do the same from `screen /dev/ttyUSB0 115200`.

---

## 6. Folder structure

```
VEH/
├── Core/            STM32CubeMX code; main.c only calls *_init() and *_update()   (IVAN)
├── Drivers/         HAL (generated, do not edit)
├── Common/          veh_types.h, veh_config.h                                       (ALEXIS)
├── Access/          access.c, lockout.c, hour_source.c (software clock)            (ALEXIS)
├── Barrier/         presence.c, servo.c, barrier.c, rc522.c, tag_reader.c, card_format.c (IVAN)
├── Interface/       buttons.c, indicators.c, terminal.c                             (LUISA)
├── Tests/           PC tests + Makefile + HAL stubs
├── Tools/           monitor.py
├── Docs/            requirements, architecture, inputs/outputs, wiring
├── VEH.ioc          CubeMX project (IVAN)
└── CMakeLists.txt, CMakePresets.json, cmake/
```

---

## 7. Git workflow

- Team branch `VEH`; personal branches `alexis-access`, `ivan-barrier`, `luisa-interface`.
- Each member commits inside their own folder; `Common/`, `Core/` and `VEH.ioc` change only after telling the team.
- Commit format: `<TYPE>: change` with `FEAT`, `FIX`, `DOCS`, `STYLE`, `REFACTOR`, `PERF`, `TEST`.
- Merge into `VEH` through a pull request reviewed by the other two members.
- Do not commit `build/` or the test executables (see `.gitignore`).

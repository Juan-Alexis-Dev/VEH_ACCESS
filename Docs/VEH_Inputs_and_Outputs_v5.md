# VEH — Inputs and Outputs (v5)

Replaces `VEH_Inputs_and_Outputs_v4.md`. Companion of `VEH_Variables_and_Architecture_v5.md` and `VEH_Requirements_v5.md`.
Lists every input and output of the node: pins, wiring, variables exchanged between modules, and how each event drives the outputs.

---

## 0. How to read this document

| Column | Meaning |
|---|---|
| **Dir** | `IN` = enters the module / the STM32. `OUT` = leaves it |
| **Name** | Pin, signal, variable or function (same names as the architecture document) |
| **Pin** | Label printed on the Blue Pill (`A8`, `B14`, …) = STM32 pin (`PA8`, `PB14`, …) |

**Levels:** the Blue Pill works at **3.3 V**. Only the servo uses **5 V**, always with a common ground.
**Unusable pins on our board:** PA4–PA7 and PB12 (faulty solder joints), PB15 (shorted to PA8). Do not connect anything to them.

---

## 1. Hardware

### 1.1 Inputs

| Dir | Name | Type | From | Pin | Description | Reqs |
|---|---|---|---|---|---|---|
| IN | `PRESENCE_SW` | Digital, internal pull-up | Limit switch (NO terminal) | PA8 | Pressed = 0 = vehicle present. Polled with 50 ms debounce | 001, 017, 028, 029, 044 |
| IN | `BTN_DELIVERY` | Digital, internal pull-up | Push-button | PB8 | Pressed = 0. Delivery identification; held at reset = record RESIDENT card | 018, 019, 045 |
| IN | `BTN_EMERGENCY` | Digital, internal pull-up | Push-button | PB14 | Pressed = 0. Emergency identification; held at reset = record VISITOR card | 007, 045 |
| IN/OUT | RC522 | SPI1 (remapped) | RC522 module | PB3 SCK, PB4 MISO, PB5 MOSI, PB6 SDA/CS, PB13 RST | Polled every 100 ms; reads UID and block 4 | 002, 043, 045, 046, 047 |
| IN | `HOUR_POT` (optional) | ADC1_IN1, 12 bits | Potentiometer | PA1 | Only if `CLOCK_USE_POT = 1`: `hour = raw × 24 / 4096` | 003 |
| IN | `USART2_RX` (optional) | UART 115200 8N1 | USB-Serial TX | PA3 | Terminal keys `r`, `v`, `b`, `x`, `h` | 045 |
| IN | `NRST` | Reset | Reset button / power-on | NRST | Barrier closed after reset | 033 |

### 1.2 Outputs

| Dir | Name | Type | To | Pin | Description | Reqs |
|---|---|---|---|---|---|---|
| OUT | `SERVO_PWM` | PWM TIM2_CH1, 50 Hz | SG90 | PA0 | 1000 µs = closed, 2000 µs = open (≈ 90°) | 008, 028, 033 |
| OUT | `LED_GREEN` | GPIO + 220 Ω | Green LED | PB0 | Barrier open; steady 2 s = card recorded | 010, 045 |
| OUT | `LED_RED` | GPIO + 220 Ω | Red LED | PB1 | Barrier closed; blinks 2 s after a rejection; fast blink 2 s = recording error | 011, 021, 045 |
| OUT | `LED_YELLOW` | GPIO + 220 Ω | Yellow LED | PB10 | Vehicle waiting with barrier closed; slow blink during lockout | 015, 031 |
| OUT | `BUZZER` (optional) | GPIO | Active buzzer | PB11 | 1 s on rejection, 5 s when a lockout starts | — |
| OUT | `USART2_TX` (optional) | UART 115200 8N1 | USB-Serial RX | PA2 | Text messages (section 3) | — |

### 1.3 Wiring

| Part | Part pin | Goes to |
|---|---|---|
| ST-LINK V2 | SWDIO / SWCLK / GND / 3.3 V | IO / CLK / G / 3.3 of the SWD header |
| SG90 servo | Orange (signal) | **A0** |
| | Red | 5 V (breadboard power module recommended, or ST-LINK 5 V) |
| | Brown | GND (common) |
| 100 µF capacitor | + / − | 5 V / GND next to the servo |
| RC522 | SDA | **B6** |
| | SCK | **B3** |
| | MOSI | **B5** |
| | MISO | **B4** |
| | IRQ | not connected |
| | GND | G |
| | RST | **B13** |
| | 3.3V | **3.3** (never 5 V) |
| Limit switch 3A 250VAC | C (common) | G |
| | NO (normally open) | **A8** |
| | NC (normally closed) | not connected |
| DELIVERY button | One leg / diagonal leg | **B8** / G |
| EMERGENCY button | One leg / diagonal leg | **B14** / G |
| Green LED | Long leg / short leg | **B0** / 220 Ω → G |
| Red LED | Long leg / short leg | **B1** / 220 Ω → G |
| Yellow LED | Long leg / short leg | **B10** / 220 Ω → G |
| Buzzer (optional) | + / − | B11 / G |
| Potentiometer (optional) | Wiper / ends | A1 / 3.3 and G (each leg in its own column) |
| USB-Serial TTL (optional) | RX / TX / GND / VCC | A2 / A3 / G / not connected (jumper at 3.3 V) |

No resistors are needed on the switch or the buttons (internal pull-ups).
If the servo uses the power module, join the module GND with the Blue Pill G.

**Checks before power-on:** no continuity between 3.3 and G or between 5 V and GND; the switch C–NO only beeps when pressed; nothing touches A8 except the switch NO wire.

### 1.4 Non-electronic

| Dir | Name | From | Description | Reqs |
|---|---|---|---|---|
| IN | Manual opening | A person | Without power the barrier arm can be lifted by hand | 037 |
| — | STM32F103C8T6 | Inspection | Photo of the board | 024 |

---

## 2. Software inputs and outputs by module

`now` = `HAL_GetTick()` in milliseconds.

### 2.1 ALEXIS — `Access/`

| Dir | Name | Type | From / To | Description |
|---|---|---|---|---|
| IN | `tag_read_count`, `tag_user_type`, `tag_in_field` | `uint16_t`, `user_type_t`, `bool` | From `Barrier/tag_reader` | New card when the count changes; card already present when a vehicle arrives |
| IN | `btn_delivery_count`, `btn_emergency_count` | `uint16_t` | From `Interface/buttons` | New press when the count changes |
| IN | `vehicle_present` | `bool` | From `Barrier/presence` | Decisions only with a vehicle; rising edge for a card already on the reader |
| IN | `barrier_state` | `barrier_state_t` | From `Barrier/barrier` | No decision unless closed |
| IN | `now` | `uint32_t` | HAL | Clock and lockout timing |
| OUT | `reference_hour`, `clock_hour`, `clock_minute` | `uint8_t` | To `Interface/`, monitor | Software clock |
| OUT | `access_result`, `access_decision_count` | `access_result_t`, `uint16_t` | To `Barrier/`, `Interface/` | Last decision and its counter |
| OUT | `user_type`, `reject_reason` | `user_type_t`, `reject_reason_t` | To `Interface/`, monitor | Who asked and why it was rejected |
| OUT | `is_locked_out` | `bool` | To `Interface/` | Lockout active |

### 2.2 IVAN — `Barrier/`

| Dir | Name | Type | From / To | Description |
|---|---|---|---|---|
| IN | PA8 level | GPIO | Limit switch | Raw input of `presence_read()` |
| IN | RC522 data | SPI1 | Reader | VersionReg, UID, block 4 |
| IN | `access_result`, `access_decision_count` | — | From `Access/` | A new authorized decision opens |
| IN | `card_req`, `card_req_count` | `card_req_t`, `uint16_t` | From `Interface/` | Card recording request |
| OUT | `vehicle_present` | `bool` | To `Access/`, `Interface/` | Debounced switch |
| OUT | `barrier_state`, `close_pending`, `vehicle_left_time_ms` | — | To `Access/`, `Interface/` | Barrier state and countdown |
| OUT | `tag_read_count`, `tag_user_type`, `current_tag`, `tag_in_field` | — | To `Access/`, `Interface/` | Card events |
| OUT | `rc522_found`, `rc522_version`, `rc522_reinit_count` | — | To `Interface/`, monitor | Reader health |
| OUT | `card_write_mode`, `card_write_ok`, `card_write_done_count` | — | To `Interface/` | Recording state and result |
| OUT | `SERVO_PWM` | PWM | Servo | `servo_set_us()` |

### 2.3 LUISA — `Interface/`

| Dir | Name | Type | From / To | Description |
|---|---|---|---|---|
| IN | PB8, PB14 levels | GPIO | Buttons | Raw input of `btn_read()` |
| IN | `barrier_state`, `vehicle_present` | — | From `Barrier/` | Green, red and yellow LEDs |
| IN | `access_result`, `access_decision_count`, `is_locked_out` | — | From `Access/` | Rejection blink, lockout blink |
| IN | `rc522_found`, `card_write_mode`, `card_write_ok`, `card_write_done_count` | — | From `Barrier/` | Boot warning and recording feedback |
| IN | PA3 (optional) | UART | USB-Serial | Terminal keys |
| OUT | `btn_delivery_count`, `btn_emergency_count` | `uint16_t` | To `Access/` | Button events |
| OUT | `btn_delivery_at_boot`, `btn_emergency_at_boot` | `bool` | Internal / `terminal.c` | Button held at reset |
| OUT | `card_req`, `card_req_count` | — | To `Barrier/` | Recording request |
| OUT | LEDs, buzzer | GPIO | Hardware | Section 1.2 and 4 |
| OUT | Messages (optional) | USART2 TX | PC | Section 3 |

---

## 3. Diagnostic outputs

### 3.1 Live monitor (`Tools/monitor.py`, through the ST-LINK)

Reads the RAM while the program runs and prints a block when anything changes:

```
Auto (microinterruptor): SI   [pin A8 = 0]
Barrera: ABIERTA   servo = 2000 us
Hora (reloj por software): 8:03
Ultima decision: #3 VISITANTE AUTORIZADO
Bloqueo: no
Botones: repartidor 5 veces [B8=1], emergencia 4 veces [B14=1]
Lector RC522: OK 0x82   tarjetas leidas: 5 (ultima: VISITANTE)   tarjeta en el lector: SI
```

### 3.2 Serial terminal (optional, USART2 115200 8N1)

| Event | Example line |
|---|---|
| Start-up | `Lector RC522: OK (version 0x82)`, `Hora: 8:00 (reloj x1)` |
| Vehicle arrives | `Auto detectado. Pase su tarjeta o presione REPARTIDOR / EMERGENCIA.` |
| Card read | `Tarjeta A1B2C3D4: RESIDENTE` (+ "ignorada" if no vehicle or barrier open) |
| Decision | `>> ACCESO AUTORIZADO: RESIDENTE (hora 8:00)` / `>> ACCESO RECHAZADO: VISITANTE - fuera de horario ...` |
| Lockout | `!! BLOQUEO de 30 s por 3 rechazos seguidos` / `Fin del bloqueo` |
| Barrier | `Barrera ABIERTA. Avance.` / `Microinterruptor libre: la barrera baja en 15 s` / `Barrera CERRADA.` |
| Recording | `[GRABAR] Tarjeta A1B2C3D4 lista.` / `... ERROR ...` |

---

## 4. From event to outputs

| Event | Input that starts it | Hardware outputs | Software | Reqs |
|---|---|---|---|---|
| Power-on / reset | NRST | Servo 1000 µs, red LED | `barrier_state = BARRIER_CLOSED`, clock = start time | 033, 003 |
| Reader not answering at start | RC522 | Green, red and yellow blink fast for 3 s | `rc522_found = false`, retry every 2 s | 047 |
| Vehicle arrives | Switch pressed ≥ 50 ms | Yellow LED | `vehicle_present = true` | 001, 015 |
| Card / button without vehicle | Card or button | Nothing | Event marked as seen, no decision | 044 |
| Card placed with vehicle | RC522 | — | `tag_read_count + 1` → decision | 002 |
| Vehicle arrives with card already on reader | Switch rising edge + `tag_in_field` | — | One decision with that card | 046 |
| Delivery / emergency button with vehicle | PB8 / PB14 | — | `btn_*_count + 1` → decision | 007, 018, 019 |
| Access authorized | Allowed at `reference_hour` | Servo 2000 µs, green on, red off, yellow off | `access_decision_count + 1`, `reject_count = 0` | 004–008, 010 |
| Access rejected | Unrecorded card, out of hours or lockout | Red blinks 2 s, (buzzer 1 s) | `reject_count + 1`, `reject_reason` set | 006, 011, 019, 043 |
| Third consecutive rejection | `reject_count == 3` | Yellow blinks for 30 s, (buzzer 5 s) | `is_locked_out = true` for 30 s | 031 |
| Vehicle passing | Switch held with barrier open | Servo stays at 2000 µs | `close_pending = false` | 029 |
| Vehicle leaves | Switch released | After 15 ± 0.5 s: servo 1000 µs, red on | Countdown from `vehicle_left_time_ms` | 028 |
| Vehicle back before 15 s | Switch pressed again | Servo stays open | Countdown cancelled | 029 |
| Card / button with barrier open | Card or button | Nothing | No decision | 034 |
| Card left on the reader | RC522 | Nothing new | `tag_in_field` stays true, no new count | 046 |
| Record card | Button held at reset | Green/yellow alternate → green 2 s (ok) or red fast 2 s (error) | `card_req` → `card_write_done_count + 1` | 045 |

---

## 5. Open points

| Point | Owner | Note |
|---|---|---|
| Servo power | IVAN | Breadboard power module (5 V, common GND) recommended; the ST-LINK 5 V pin caused resets during tests |
| Manual opening evidence | IVAN | Video of lifting the barrier by hand without power (037) |
| Board photo | IVAN | STM32F103C8T6 marking (024) |
| Faulty pins | Team | PA4–PA7, PB12 unusable and PB15 shorted to PA8 on our Blue Pill; another board can use the original pins after updating `VEH.ioc` and `main.h` |

---

## 6. Peer review of inputs and outputs

| Owner | Rows | Reviewer |
|---|---|---|
| ALEXIS | 1.1 `HOUR_POT`; 2.1 | IVAN |
| IVAN | 1.1 `PRESENCE_SW`, RC522, `NRST`; 1.2 `SERVO_PWM`; 1.3 servo, RC522, switch; 1.4; 2.2 | LUISA |
| LUISA | 1.1 buttons, `USART2_RX`; 1.2 LEDs, buzzer, `USART2_TX`; 1.3 buttons, LEDs, USB-Serial; 2.3; 3 | ALEXIS |

For each row the reviewer checks: names and types match the architecture document; direction and owner; pin matches `VEH.ioc`; level is 3.3 V (servo 5 V with common ground); the signal was **seen on the real prototype** (LED, multimeter or monitor), not only in code; the requirement's acceptance criterion is met.

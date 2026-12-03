# VEH — Variable Names and Architecture (v5)

Replaces `VEH_Variables_and_Architecture_v4.md`. Requirements: `VEH_Requirements_v5.md`. Pins and wiring: `VEH_Inputs_and_Outputs_v5.md`.

Goal: one common vocabulary (variables) and one common structure (folders and files) so the three modules connect without surprises.

---

## 0. What changed in v5

| v4 | v5 |
|---|---|
| Presence: 3-pin button module | **Limit switch** on PA8 (internal pull-up, pressed = 0) |
| `user_table.c` maps UIDs to user types | **Type stored on the card**: `card_format.c` encodes/decodes block 4; `user_table.c` removed |
| RC522 driver "to add" | **`rc522.c`**: minimal MFRC522 driver over SPI1 (WUPA, anticollision, select, auth, read, write, halt, antenna on/off) |
| `tag_reader.c` filters repeats by time (2 s) | Antenna is switched **off between polls**; a card is "new" when it appears after ≥ 3 empty polls; `tag_in_field` published |
| Delivery/emergency are RFID users | **Buttons**: `Interface/buttons.c` publishes `btn_delivery_count` and `btn_emergency_count` |
| `hour_source.c`: potentiometer → hour | **Software clock**: `clock_init()`, `clock_update()`, `clock_set()`; potentiometer optional (`CLOCK_USE_POT`) |
| Close 3 s after vehicle leaves | `CLOSE_DELAY_MS = 15000` |
| `display.c`, `event_log.c`, `exit_button.c`, `visitor_stay.c` | **Removed** |
| — | `Interface/terminal.c` (optional USART2 messages and card-recording keys) |
| — | `Tools/monitor.py` (live view through the ST-LINK) |
| SPI1 on PA5–PA7, NSS PA4 | SPI1 **remapped** to PB3–PB5, NSS on **PB6** |

---

## 1. Naming conventions (everyone follows these)

| Item | Rule | Example |
|---|---|---|
| Language | English identifiers, no accents (comments may be in Spanish) | `reference_hour` |
| Variables and functions | `snake_case`, prefixed by module | `access_decide()`, `barrier_state` |
| Constants and `#define` | `UPPER_CASE`, unit at the end | `CLOSE_DELAY_MS`, `TAG_POLL_MS` |
| Enum values | `UPPER_CASE` with a type prefix | `USER_RESIDENT`, `BARRIER_OPEN` |
| Types | `snake_case` + `_t` | `user_type_t` |
| Booleans | `is_` / `has_` or a clear state noun | `is_locked_out`, `vehicle_present` |
| Times | Milliseconds, suffix `_ms` | `vehicle_left_time_ms` |
| Hours | `0–23`, suffix `_hour` | `clock_hour` |
| Event counters | Suffix `_count`; the producer increases it, each consumer compares with its own copy | `tag_read_count` |

**Module prefixes:**

| Prefix | Module | Owner |
|---|---|---|
| `access_` / `clock_` / `hour_` / `lockout_` | Decision, rules, software clock, lockout | ALEXIS |
| `barrier_` / `presence_` / `tag_` / `rc522_` / `card_` / `servo_` | Barrier, limit switch, RFID reader, card format, servo | IVAN |
| `btn_` / `ind_` / `term_` | Buttons, LEDs, terminal | LUISA |

**Golden rule:** each shared variable has **one owner**. Only the owner writes it; the others only read it.

**Event counter rule:** a consumer never clears another module's variable. The producer increases a counter (`tag_read_count`, `access_decision_count`, `btn_delivery_count`, `btn_emergency_count`, `card_req_count`, `card_write_done_count`); each consumer keeps the last value it processed. A different value means a **new** event.

**Timing rule:** no `_update()` function may block. All delays use `HAL_GetTick()`. The only blocking waits are in `rc522_init()` (~100 ms, at start-up or when the reader is re-initialized) and the 5 ms antenna settle is handled without blocking.

---

## 2. Shared types — `Common/veh_types.h`

```c
#define TAG_ID_MAX_LEN 10                 /* RC522 UID: 4, 7 or 10 bytes (4 used) */

typedef struct { uint8_t id[TAG_ID_MAX_LEN]; uint8_t len; } tag_id_t;

typedef enum {
    USER_NONE,          /* unrecorded or unreadable card */
    USER_RESIDENT,      /* card recorded as resident */
    USER_VISITOR,       /* card recorded as visitor */
    USER_DELIVERY,      /* DELIVERY button */
    USER_EMERGENCY      /* EMERGENCY button */
} user_type_t;

typedef enum { ACCESS_PENDING, ACCESS_AUTHORIZED, ACCESS_REJECTED } access_result_t;

typedef enum {
    REASON_NONE,
    REASON_UNKNOWN_CARD,    /* unrecorded card */
    REASON_OUT_OF_HOURS,    /* outside the user's time window */
    REASON_LOCKED           /* lockout after 3 rejections */
} reject_reason_t;

typedef enum { BARRIER_CLOSED, BARRIER_OPEN } barrier_state_t;
```

`Barrier/card_format.h` adds:

```c
typedef enum { CARD_REQ_NONE, CARD_REQ_RESIDENT, CARD_REQ_VISITOR, CARD_REQ_ERASE } card_req_t;
```

---

## 3. Shared constants — `Common/veh_config.h`

### 3.1 Rules and timing

| Constant | Value | Requirement |
|---|---|---|
| `VISITOR_START_HOUR` / `VISITOR_END_HOUR` | 7 / 22 (end excluded) | 005, 006 |
| `DELIVERY_START_HOUR` / `DELIVERY_END_HOUR` | 8 / 18 (end excluded) | 018, 019 |
| `CLOSE_DELAY_MS` | 15000 | 028 |
| `MAX_CONSECUTIVE_REJECTS` | 3 | 031 |
| `LOCKOUT_MS` | 30000 | 031 |
| `REJECT_LED_MS` | 2000 | 011 |
| `REJECT_BUZZER_MS` / `LOCKOUT_ALARM_MS` | 1000 / 5000 | Optional buzzer |

### 3.2 Software clock

| Constant | Default | Meaning |
|---|---|---|
| `CLOCK_START_HOUR` | 8 | Hour at power-on / reset |
| `CLOCK_START_MINUTE` | 0 | Minute at power-on / reset |
| `CLOCK_SPEED` | 1 | Clock milliseconds per real millisecond (1 = real time, 60 = 1 h per minute) |
| `CLOCK_USE_POT` | 0 | 1 = moving the potentiometer sets the hour |
| `POT_READ_MS` | 100 | Potentiometer read period (only if `CLOCK_USE_POT = 1`) |

The four clock constants are wrapped in `#ifndef` so the PC tests can override them with `-D`.

### 3.3 Inputs and reader

| Constant | Value | Meaning |
|---|---|---|
| `PRESENCE_DEBOUNCE_MS` | 50 | Limit switch debounce |
| `PRESENCE_ACTIVE_LEVEL` | 0 | PA8 level when the switch is pressed |
| `BTN_DEBOUNCE_MS` | 50 | Button debounce |
| `TAG_POLL_MS` | 100 | Reader poll period |
| `TAG_FIELD_SETTLE_MS` | 5 | Wait after turning the antenna on |
| `TAG_GONE_POLLS` | 3 | Empty polls before a card counts as removed |
| `RC522_RETRY_MS` | 2000 | Re-initialization period when the reader is lost |
| `CARD_DATA_BLOCK` | 4 | Card block that stores the user type |
| `CARD_TYPE_RESIDENT` / `CARD_TYPE_VISITOR` | `'R'` / `'V'` | Type byte |
| `TERM_BAUD` | 115200 | Optional terminal |

`Barrier/servo.h`: `SERVO_US_CLOSED 1000`, `SERVO_US_OPEN 2000`.

---

## 4. Variables by team member

### ALEXIS — `Access/`

| Variable / function | Type | Purpose | Reqs |
|---|---|---|---|
| `reference_hour` | `uint8_t` | Hour used for decisions (= `clock_hour`) | 003 |
| `user_type` | `user_type_t` | Who asked for access last | 002 |
| `access_result` | `access_result_t` | Last decision | 004–007, 018, 019, 043 |
| `reject_reason` | `reject_reason_t` | Reason of the last rejection | 006, 019, 031, 043 |
| `access_decision_count` | `uint16_t` | +1 on every decision | — |
| `clock_hour` / `clock_minute` | `uint8_t` | Software clock | 003 |
| `adc_hour` | `uint8_t` | Last hour read from the potentiometer (optional) | 003 |
| `reject_count` | `uint8_t` | Consecutive rejections | 031 |
| `is_locked_out` / `lockout_start_ms` | `bool` / `uint32_t` | Lockout state | 031 |
| `access_is_allowed(type, hour)` | → `bool` | Time-window rules | 004–007, 018, 019 |
| `access_decide(type, hour, now)` | function | Sets result and reason, updates lockout, +1 decision count | 027, 031, 043 |
| `access_init()` / `access_update()` | functions | Clock tick, lockout tick, new-event detection and decision | 044, 046 |
| `clock_init()` / `clock_update()` / `clock_set()` | functions | Software clock | 003 |
| `hour_read_adc()` / `hour_from_raw()` | functions | Potentiometer (only if `CLOCK_USE_POT = 1`) | 003 |
| `lockout_on_reject()` / `lockout_on_success()` / `lockout_update()` | functions | Lockout rule | 031 |

Internal (static): `last_tag_count`, `last_delivery_count`, `last_emergency_count`, `last_vehicle_present`, `last_tick_ms`, `pending_ms`.

### IVAN — `Barrier/`

| Variable / function | Type | Purpose | Reqs |
|---|---|---|---|
| `vehicle_present` | `bool` | Debounced limit switch | 001 |
| `presence_raw` / `presence_edge_ms` | `bool` / `uint32_t` | Debounce state | 001 |
| `barrier_state` | `barrier_state_t` | Barrier state | 008, 033 |
| `barrier_open_time_ms` | `uint32_t` | Time open | — |
| `close_pending` / `vehicle_left_time_ms` | `bool` / `uint32_t` | 15 s close countdown | 028, 029 |
| `rc522_found` / `rc522_version` | `bool` / `uint8_t` | Reader answering, VersionReg (checked on every poll) | 047 |
| `rc522_reinit_count` | `uint16_t` | Reader re-initializations | 047 |
| `current_tag` | `tag_id_t` | UID of the last card | 002 |
| `tag_user_type` | `user_type_t` | Type recorded on that card | 002, 043 |
| `tag_read_count` | `uint16_t` | +1 each time a card is placed | 002 |
| `tag_in_field` | `bool` | A card is on the reader now | 046 |
| `card_write_mode` / `card_write_ok` / `card_write_done_count` | `card_req_t` / `bool` / `uint16_t` | Card recording state and result | 045 |
| `presence_init()` / `presence_read()` | functions | Limit switch | 001 |
| `servo_init()` / `servo_set_us()` | functions | PWM on TIM2_CH1 | 008 |
| `barrier_init()` / `barrier_update()` | functions | State machine (6.3) | 008, 017, 028, 029, 033, 034 |
| `tag_reader_init()` / `tag_read()` | functions | Poll scheduler, card reading and recording | 002, 045, 046, 047 |
| `rc522_*()` | functions | MFRC522 driver | 002, 045 |
| `card_encode()` / `card_decode()` | functions | Block-4 format (pure, PC-tested) | 002, 045 |

### LUISA — `Interface/`

| Variable / function | Type | Purpose | Reqs |
|---|---|---|---|
| `btn_delivery_count` / `btn_emergency_count` | `uint16_t` | +1 per press (debounced) | 007, 018, 019 |
| `btn_delivery_at_boot` / `btn_emergency_at_boot` | `bool` | Button held at reset → card recording | 045 |
| `card_req` / `card_req_count` | `card_req_t` / `uint16_t` | Card recording request (from buttons at boot or terminal keys) | 045 |
| `btn_init()` / `btn_read()` | functions | Buttons | 007, 018, 019 |
| `ind_init()` / `ind_update()` | functions | LEDs (and optional buzzer) | 010, 011, 015, 021, 031, 045, 047 |
| `term_init()` / `term_update()` / `term_printf()` | functions | Optional USART2 messages and keys | — |

---

## 5. Who writes and who reads (contract)

| Shared variable | Writes (owner) | Reads |
|---|---|---|
| `vehicle_present` | IVAN | ALEXIS, LUISA, IVAN (barrier) |
| `barrier_state`, `close_pending`, `vehicle_left_time_ms` | IVAN | ALEXIS, LUISA |
| `tag_read_count`, `tag_user_type`, `current_tag`, `tag_in_field` | IVAN | ALEXIS, LUISA |
| `rc522_found`, `rc522_version`, `card_write_mode`, `card_write_ok`, `card_write_done_count` | IVAN | LUISA |
| `reference_hour`, `clock_hour`, `clock_minute` | ALEXIS | LUISA |
| `access_result`, `access_decision_count`, `user_type`, `reject_reason` | ALEXIS | IVAN, LUISA |
| `is_locked_out` | ALEXIS | LUISA |
| `btn_delivery_count`, `btn_emergency_count` | LUISA | ALEXIS |
| `card_req`, `card_req_count` | LUISA | IVAN |

**Data flow:**

```
RC522 ──► tag_read (IVAN) ──► tag_read_count / tag_user_type / tag_in_field ─┐
Buttons PB8/PB14 ──► btn_read (LUISA) ──► btn_*_count ───────────────────────┼─► access_update (ALEXIS)
Limit switch PA8 ──► presence_read (IVAN) ──► vehicle_present ───────────────┤      │ clock, rules, lockout
                                                                             │      ▼ access_result / access_decision_count
                                                                             └─► barrier_update (IVAN) ──► servo PA0
                                                                                      │ barrier_state
                                                                                      ▼
                                                            ind_update / term_update (LUISA) ──► LEDs, (buzzer), (USART2)
Buttons held at reset ──► card_req (LUISA) ──► tag_read (IVAN) records the card ──► card_write_done_count ──► LEDs
```

---

## 6. Architecture

### 6.1 Principles

- One folder per module, one owner per folder.
- Each module exposes a `.h` (what it offers) and implements a `.c`.
- Each module defines its own variables in its `.c` and exposes them with `extern`.
- `main.c` only calls `_init()` once and `_update()` in the loop.
- Pure logic is separated from hardware so it can be tested on a PC (`access.c`, `lockout.c`, `hour_source.c`, `card_format.c`, `barrier.c`, `presence.c`, `buttons.c`, `indicators.c`, `terminal.c` with HAL stubs).

### 6.2 Folder tree

```
VEH/
├── Core/                       STM32CubeMX (IVAN)
│   ├── Inc/main.h              pin labels
│   └── Src/main.c, gpio.c, spi.c, tim.c, adc.c, usart.c ...
├── Drivers/                    HAL (do not edit)
├── Common/                     (ALEXIS)
│   ├── veh_types.h
│   └── veh_config.h
├── Access/                     (ALEXIS)
│   ├── access.h / access.c
│   ├── lockout.h / lockout.c
│   └── hour_source.h / hour_source.c      software clock (+ optional potentiometer)
├── Barrier/                    (IVAN)
│   ├── presence.h / presence.c            limit switch
│   ├── servo.h / servo.c
│   ├── barrier.h / barrier.c              state machine
│   ├── rc522.h / rc522.c                  MFRC522 driver (SPI1)
│   ├── tag_reader.h / tag_reader.c        poll scheduler, read/record cards
│   └── card_format.h / card_format.c      block-4 format
├── Interface/                  (LUISA)
│   ├── buttons.h / buttons.c
│   ├── indicators.h / indicators.c
│   └── terminal.h / terminal.c            optional serial terminal
├── Tests/                      Makefile, stubs/, test_access.c, test_card.c, test_clock.c, test_system.c
├── Tools/monitor.py            live view through the ST-LINK
├── Docs/                       requirements, architecture, inputs/outputs, wiring
├── VEH.ioc                     (IVAN)
├── CMakeLists.txt, CMakePresets.json, cmake/
├── README.md, LEEME.md
```

Removed since v4: `user_table.*`, `visitor_stay.*`, `display.*`, `event_log.*`, `exit_button.*`, `ssd1306/`, `tag_frame.*`, `test_barrier.c`, `test_interface.c` (covered by `test_system.c`).

### 6.3 Barrier state machine — `barrier_update()`

| State | Event | Action / next state |
|---|---|---|
| start-up | `barrier_init()` | Servo 1000 µs → `BARRIER_CLOSED` (033) |
| `BARRIER_CLOSED` | New `access_decision_count` with `ACCESS_AUTHORIZED` | Servo 2000 µs → `BARRIER_OPEN` (008) |
| `BARRIER_CLOSED` | Rejection or no identification | Stay closed (017) |
| `BARRIER_OPEN` | `vehicle_present` true | `close_pending = false` (029) |
| `BARRIER_OPEN` | `vehicle_present` false and no countdown | `close_pending = true`, `vehicle_left_time_ms = now` |
| `BARRIER_OPEN` | `close_pending` and `now − vehicle_left_time_ms ≥ CLOSE_DELAY_MS` | Servo 1000 µs → `BARRIER_CLOSED` (028) |

New cards and buttons while open never reach the barrier: `access_update()` does not decide when the barrier is not closed (034).

### 6.4 Decision — `access_update()`

1. `reference_hour = clock_update()`; `lockout_update(now)`.
2. Detect new events: `tag_read_count`, `btn_delivery_count`, `btn_emergency_count` changed (all are marked as seen).
3. If a vehicle just arrived (`vehicle_present` rising edge) and `tag_in_field`, treat it as a new card (046).
4. If `barrier_state != BARRIER_CLOSED` or `!vehicle_present` → no decision (034, 044).
5. Priority: emergency → delivery → card. `access_decide(type, reference_hour, now)`:
   - `USER_NONE` → reject, `REASON_UNKNOWN_CARD`
   - locked out and type is not resident/emergency → reject, `REASON_LOCKED`
   - outside the time window → reject, `REASON_OUT_OF_HOURS`
   - otherwise authorize; rejections feed `lockout_on_reject()`, authorizations reset the counter.

### 6.5 RFID reader — `tag_read()`

Every `TAG_POLL_MS`: antenna on → wait `TAG_FIELD_SETTLE_MS` → `poll_once()` → antenna off.
`poll_once()`: check VersionReg (lost → `rc522_found = false`, re-init every `RC522_RETRY_MS`), WUPA + anticollision + select. No card for `TAG_GONE_POLLS` polls → `tag_in_field = false`. Card present:
- recording requested → write block 4, read it back, `card_write_done_count++`;
- same UID still on the reader → nothing;
- new card → authenticate (factory key A), read block 4, `card_decode()`; on a read error the card is retried on the next poll; on success publish `tag_user_type`, `tag_read_count++`, `tag_in_field = true`.

### 6.6 Main loop (`Core/Src/main.c`, inside `USER CODE` blocks)

```
init:  barrier_init → presence_init → btn_init → tag_reader_init → access_init → ind_init → term_init
loop:  tag_read → presence_read → btn_read → access_update → barrier_update → ind_update → term_update
```

Order: inputs → decision → outputs. `btn_init()` runs before `tag_reader_init()` so a button held at reset is captured immediately.

### 6.7 Peripherals (`VEH.ioc`)

| Function | Peripheral / pin |
|---|---|
| Servo | TIM2_CH1 PA0, 50 Hz (prescaler 71, period 19999) |
| Potentiometer (optional) | ADC1_IN1 PA1 |
| Terminal (optional) | USART2 PA2 TX / PA3 RX, 115200 8N1, polling |
| RC522 | SPI1 remapped: PB3 SCK, PB4 MISO, PB5 MOSI; prescaler 64 (1.125 MHz), CPOL low, CPHA 1 edge; PB6 NSS and PB13 RST as GPIO outputs (initial high) |
| Limit switch | PA8 input, pull-up |
| Buttons | PB8 (delivery), PB14 (emergency) inputs, pull-up |
| LEDs / buzzer | PB0, PB1, PB10 / PB11 outputs |
| SWD | PA13 / PA14 (JTAG disabled, frees PB3/PB4) |

### 6.8 Who can `#include` whom

| Module | May include | Must not |
|---|---|---|
| `Access/` | `Common/`, `Barrier/tag_reader.h`, `barrier.h`, `presence.h`, `Interface/buttons.h` | `servo.h`, `rc522.h`, `indicators.h`, `terminal.h` |
| `Barrier/` | `Common/`, `Access/access.h`, `Interface/terminal.h` (card request only) | `indicators.h`, `buttons.h` |
| `Interface/` | `Common/`, any public `Access/` and `Barrier/` header (read only) | Writing another module's variables |

### 6.9 Git workflow

- Team branch `VEH`; personal branches `alexis-access`, `ivan-barrier`, `luisa-interface`.
- Commit format `<TYPE>: change` (`FEAT`, `FIX`, `DOCS`, `STYLE`, `REFACTOR`, `PERF`, `TEST`).
- Pull request into `VEH` after `cd Tests && make` passes and the reviewer approves.
- Do not commit `build/` or test executables.

---

## 7. Peer review

| Owner | Module | Reviewer |
|---|---|---|
| ALEXIS | `Access/`, `Common/` | IVAN (and LUISA for `Common/`) |
| IVAN | `Barrier/`, `Core/`, `VEH.ioc` | LUISA (and ALEXIS for `VEH.ioc` / `main.c`) |
| LUISA | `Interface/` | ALEXIS |

| Module | Points to check |
|---|---|
| `Access/` | Windows 7–22 and 8–18 with end excluded; resident and emergency always; unrecorded card rejected; lockout rule (3 → 30 s, resident/emergency still pass); no decision without vehicle or with barrier open; one decision for a card already on the reader; clock rollover; `test_access`, `test_clock` pass |
| `Barrier/` | Debounce 50 ms; closed at start; 15 ± 0.5 s close; no close while vehicle present; antenna off between polls; reader re-init; card write verified by read-back; no `HAL_Delay()` in `_update()` paths |
| `Interface/` | Button debounce and one count per press; button held at reset starts recording; LED priorities (reader lost at boot, recording, write result, normal states); `test_system` passes |
| All | Naming (section 1), one owner per variable (section 5), include rules (6.8) |

Review log:

| Date | Module / file | Owner | Reviewer | Requirements checked | Result | Comments |
|---|---|---|---|---|---|---|
| | | | | | | |

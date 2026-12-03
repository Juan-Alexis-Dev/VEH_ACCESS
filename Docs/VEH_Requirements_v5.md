# VEH — Requirements (v5)

Replaces `VEH_Requirements_v4_local.md`. Companion documents: `VEH_Variables_and_Architecture_v5.md` and `VEH_Inputs_and_Outputs_v5.md`.
Original IDs are kept for traceability. New requirements start at VEH-REQ-044. Removed requirements are listed in section 3.

---

## 1. Scope changes since v4

| v4 | v5 |
|---|---|
| 3-pin push-button module as presence sensor | **Limit switch 3A 250VAC** (COM → GND, NO → PA8, internal pull-up) |
| User type looked up in a UID table | **User type stored on the card** (block 4 of a MIFARE Classic 1K card) |
| Delivery and emergency identified by RFID tag | **Dedicated push-buttons**: DELIVERY (PB8) and EMERGENCY (PB14) |
| Hour from the potentiometer | **Software clock** with configurable start time and speed (potentiometer optional) |
| Barrier closes 3 s after the vehicle leaves | **Closes 15 s** after the limit switch is released |
| OLED display, event log over USART2, exit button, buzzer, 4-hour visitor notice, open-too-long alarm | **Removed** (section 3). LEDs are the only on-site indicators |
| — | **Card recording** on the node itself (hold a button at reset) |
| — | **Card already on the reader** when a vehicle arrives is evaluated once |
| — | **RC522 health check** with automatic re-initialization |
| RC522 on PA4–PA7, buttons on PB12 | RC522 on **PB3–PB6** (SPI1 remap), delivery button on **PB8** (PA4–PA7 and PB12 faulty on our board; PB15 shorted to PA8) |

**How a vehicle is simulated in tests:** pressing and holding the limit switch = a car is in front of / passing through the barrier; releasing it = the car has left.

---

## 2. Current requirements

Status values: Draft → Implemented → Verified.

### 2.1 Functional requirements

| ID | Requirement | Priority | Source | Acceptance criterion | Verification | Status |
|---|---|---|---|---|---|---|
| VEH-REQ-001 **(mod)** | The system shall detect a vehicle in the passage zone using the limit switch. | HIGH | VEH team | With the switch pressed for at least 50 ms, `vehicle_present` becomes true; when released, it becomes false. Level changes shorter than 50 ms are ignored. 5 of 5 tests. | Test | Implemented |
| VEH-REQ-002 **(mod)** | The system shall determine whether an RFID card belongs to a resident or a visitor from the data recorded on the card. | HIGH | VEH team | A card recorded as resident is identified as `USER_RESIDENT` and one recorded as visitor as `USER_VISITOR`, 4 of 4 tests each. | Test | Implemented |
| VEH-REQ-003 **(mod)** | The system shall keep a reference hour (0–23) with a software clock that starts at a configurable time and advances at a configurable speed. | HIGH | VEH team | With `CLOCK_START_HOUR = 6` and `CLOCK_SPEED = 60`, the hour is 6 at start, 7 after 60 s and 8 after 120 s; 23:59 rolls over to 0:00. | Test | Implemented |
| VEH-REQ-004 | The system shall authorize a resident at any reference hour. | HIGH | VEH team | Hours 0, 6, 12 and 23: authorized 4 of 4. | Test | Implemented |
| VEH-REQ-005 | The system shall authorize a visitor when the reference hour is ≥ 7 and < 22. | HIGH | VEH team | Hours 7, 12 and 21: authorized 3 of 3. | Test | Implemented |
| VEH-REQ-006 | The system shall reject a visitor when the reference hour is < 7 or ≥ 22. | HIGH | VEH team | Hours 0, 6, 22 and 23: rejected 4 of 4. | Test | Implemented |
| VEH-REQ-007 **(mod)** | The system shall authorize an emergency vehicle, identified with the EMERGENCY button, at any hour. | HIGH | VEH team | Hours 0, 6 and 22: authorized 3 of 3. | Test | Implemented |
| VEH-REQ-008 | The system shall open the barrier when access is authorized. | HIGH | VEH team | After an authorized decision the servo pulse changes from 1000 µs to 2000 µs and `barrier_state` becomes `BARRIER_OPEN`. | Test | Implemented |
| VEH-REQ-010 **(mod)** | The system shall turn on the green LED while the barrier is open. | MEDIUM | VEH team | Green LED on while open, off while closed. | Test | Implemented |
| VEH-REQ-011 **(mod)** | The system shall indicate a rejected access by blinking the red LED. | MEDIUM | VEH team | After a rejection the red LED blinks for 2 s (± 0.2 s) and then stays on. | Test | Implemented |
| VEH-REQ-015 **(mod)** | The system shall turn on the yellow LED while a vehicle is waiting for identification. | MEDIUM | VEH team | With the switch pressed and the barrier closed, the yellow LED is on; it turns off when the switch is released or the barrier opens. | Test | Implemented |
| VEH-REQ-017 **(mod)** | The system shall keep the barrier closed while no valid identification is received. | HIGH | VEH team | With the switch pressed and no card or button, the barrier stays closed for 30 s. | Test | Implemented |
| VEH-REQ-018 **(mod)** | The system shall authorize a delivery vehicle, identified with the DELIVERY button, when the hour is ≥ 8 and < 18. | MEDIUM | VEH team | Hours 8, 12 and 17: authorized 3 of 3. | Test | Implemented |
| VEH-REQ-019 **(mod)** | The system shall reject a delivery vehicle when the hour is < 8 or ≥ 18. | MEDIUM | VEH team | Hours 0, 7, 18 and 23: rejected 4 of 4. | Test | Implemented |
| VEH-REQ-021 | The system shall turn on the red LED while the barrier is closed. | MEDIUM | VEH team | Red LED on while closed, off while open. | Test | Implemented |
| VEH-REQ-043 **(mod)** | The system shall reject a card that has no user type recorded (`USER_NONE`). | MEDIUM | ALEXIS | An unrecorded card is rejected with reason "unrecorded card" and the barrier stays closed, 4 of 4 tests. | Test | Implemented |
| VEH-REQ-044 **(new)** | The system shall ignore cards and buttons when no vehicle is detected. | HIGH | VEH team | With the switch released, a card or button press produces no decision and the barrier stays closed, 3 of 3. | Test | Implemented |
| VEH-REQ-045 **(new)** | The system shall record the user type on a card: holding DELIVERY at reset records a resident card, holding EMERGENCY records a visitor card. | MEDIUM | VEH team | After recording, reading the card returns the recorded type; green LED steady 2 s on success, red fast blink 2 s on failure. 3 of 3 per type. | Test | Implemented |
| VEH-REQ-046 **(new)** | The system shall evaluate a card that is already on the reader when a vehicle arrives, once. | MEDIUM | VEH team | Card placed first, then switch pressed: exactly one decision. Card left on the reader: no further decisions until it is removed for at least 0.5 s and placed again. | Test | Implemented |

### 2.2 Interface requirements (constraints)

| ID | Requirement | Priority | Source | Acceptance criterion | Verification | Status |
|---|---|---|---|---|---|---|
| VEH-REQ-024 | The system shall be implemented with an STM32F103C8T6. | HIGH | Course constraint | The controller on the board is an STM32F103C8T6. | Inspection | Implemented |

### 2.3 Performance and timing requirements

| ID | Requirement | Priority | Source | Acceptance criterion | Verification | Status |
|---|---|---|---|---|---|---|
| VEH-REQ-027 | The system shall decide on access within 2 s after reading the card or button. | HIGH | VEH team | 10 of 10 tests with t ≤ 2 s between identification and servo movement. | Test | Implemented |
| VEH-REQ-028 **(mod)** | The system shall close the barrier 15 ± 0.5 s after the vehicle is no longer detected. | HIGH | VEH team | 5 of 5 tests, stopwatch between releasing the switch and the servo closing: 14.5–15.5 s. | Test | Implemented |

### 2.4 Diagnostics and basic functional safety

| ID | Requirement | Priority | Source | Acceptance criterion | Verification | Status |
|---|---|---|---|---|---|---|
| VEH-REQ-029 **(mod)** | The system shall not close the barrier while a vehicle is detected, and shall cancel a pending close if a vehicle is detected again. | HIGH | VEH team | Switch held 20 s with barrier open: stays open. Released and pressed again after 8 s: stays open. | Test | Implemented |
| VEH-REQ-031 **(mod)** | After 3 consecutive rejections the system shall reject visitors, delivery and unrecorded cards for 30 s, while still authorizing residents and emergency vehicles. | MEDIUM | VEH team | After 3 rejections: visitor in hours rejected (reason "lockout"), resident authorized; after 30 s the visitor is authorized. Yellow LED blinks during lockout. | Test | Implemented |
| VEH-REQ-033 | The system shall keep the barrier closed at power-on or reset. | HIGH | VEH team | 5 of 5 resets: servo at 1000 µs, red LED on. | Test | Implemented |
| VEH-REQ-034 **(mod)** | The system shall ignore new cards and button presses while the barrier is open. | MEDIUM | VEH team | With the barrier open, a card or button press produces no new decision and does not restart the close countdown, 3 of 3. | Test | Implemented |
| VEH-REQ-037 | The system shall allow the barrier to be opened by hand when there is no power. | MEDIUM | VEH team | Without power, the barrier arm can be lifted by hand without tools, 3 of 3. | Demonstration | Draft |
| VEH-REQ-047 **(new)** | The system shall detect when the RFID reader stops responding and try to re-initialize it every 2 s. | LOW | VEH team | At power-on with the reader disconnected, the three LEDs blink for 3 s; after connecting it, the reader is detected within 2 s and `rc522_reinit_count` increases. | Test | Implemented |

**Total current requirements: 28** (19 functional, 1 interface, 2 timing, 6 safety/diagnostics).

---

## 3. Removed requirements

| ID | Topic | Reason |
|---|---|---|
| VEH-REQ-009 | Exit button opens the barrier | Exit control not part of the final scope |
| VEH-REQ-012 | Buzzer on rejection | Buzzer not installed (the code still drives PB11 if one is added) |
| VEH-REQ-013 | Local log of access events | Event log removed; decisions are visible with `Tools/monitor.py` and, optionally, on the serial terminal |
| VEH-REQ-014 | Display shows the access result | OLED removed |
| VEH-REQ-016 | Display shows "Identify yourself" | OLED removed; the yellow LED covers this (015) |
| VEH-REQ-020 | Local log of exits | Exit control removed |
| VEH-REQ-026 | Visitor 4-hour stay notice | Removed with the display and the log |
| VEH-REQ-030 | Alarm when the barrier stays open > 15 s | Conflicts with the 15 s closing rule; a car may legitimately keep the barrier open longer |
| VEH-REQ-035 | Buzzer alarm when a lockout starts | Buzzer not installed (lockout is shown by the blinking yellow LED) |
| VEH-REQ-022, 023, 025, 032, 036, 038–042 | Gateway communication | Already removed in v4 |

---

## 4. Hardware impact

| Function | Pin | Note |
|---|---|---|
| Limit switch | PA8, input with pull-up | Pressed = 0 (`PRESENCE_ACTIVE_LEVEL = 0`) |
| DELIVERY button | PB8, input with pull-up | Moved from PB12 (faulty) and PB15 (shorted to PA8) |
| EMERGENCY button | PB14, input with pull-up | |
| RC522 | SPI1 remapped: PB3 SCK, PB4 MISO, PB5 MOSI; PB6 SDA (CS); PB13 RST; 3.3 V | Moved from PA4–PA7 (faulty) |
| Servo | PA0, TIM2_CH1, 50 Hz | 1000 µs closed, 2000 µs open |
| LEDs | PB0 green, PB1 red, PB10 yellow | |
| Optional | PB11 buzzer, PA2/PA3 USART2 terminal, PA1 potentiometer | |

---

## 5. Work split and review

| Member | Module | Requirements |
|---|---|---|
| ALEXIS | `Access/`, `Common/` | 002 (decoding rule), 003, 004, 005, 006, 007, 018, 019, 027, 031, 043, 044, 046 (decision on arrival) |
| IVAN | `Barrier/`, `Core/`, `VEH.ioc` | 001, 002 (reader), 008, 017, 024, 028, 029, 033, 034, 037, 045 (card writing), 046 (card presence), 047 |
| LUISA | `Interface/` | 010, 011, 015, 021, 045 (buttons at reset and LED feedback) |

Review ring: ALEXIS reviews LUISA, IVAN reviews ALEXIS, LUISA reviews IVAN. Review states: Pending → Ready for review → In review → With comments → Approved.

| ID | Topic | Owner(s) | Reviewer(s) | Review status |
|---|---|---|---|---|
| VEH-REQ-001 | Vehicle detection (limit switch) | IVAN | LUISA | Pending |
| VEH-REQ-002 | User type from card | IVAN, ALEXIS | LUISA, IVAN | Pending |
| VEH-REQ-003 | Software clock | ALEXIS | IVAN | Pending |
| VEH-REQ-004 | Resident any hour | ALEXIS | IVAN | Pending |
| VEH-REQ-005 | Visitor in hours | ALEXIS | IVAN | Pending |
| VEH-REQ-006 | Visitor out of hours | ALEXIS | IVAN | Pending |
| VEH-REQ-007 | Emergency button | ALEXIS | IVAN | Pending |
| VEH-REQ-008 | Barrier opens | IVAN | LUISA | Pending |
| VEH-REQ-010 | Green LED | LUISA | ALEXIS | Pending |
| VEH-REQ-011 | Red LED on rejection | LUISA | ALEXIS | Pending |
| VEH-REQ-015 | Yellow LED waiting | LUISA | ALEXIS | Pending |
| VEH-REQ-017 | Closed without identification | IVAN | LUISA | Pending |
| VEH-REQ-018 | Delivery in hours | ALEXIS | IVAN | Pending |
| VEH-REQ-019 | Delivery out of hours | ALEXIS | IVAN | Pending |
| VEH-REQ-021 | Red LED barrier closed | LUISA | ALEXIS | Pending |
| VEH-REQ-024 | STM32F103C8T6 | IVAN | LUISA | Pending |
| VEH-REQ-027 | Decision ≤ 2 s | ALEXIS | IVAN | Pending |
| VEH-REQ-028 | Close after 15 s | IVAN | LUISA | Pending |
| VEH-REQ-029 | No close with vehicle | IVAN | LUISA | Pending |
| VEH-REQ-031 | Lockout | ALEXIS | IVAN | Pending |
| VEH-REQ-033 | Closed at start | IVAN | LUISA | Pending |
| VEH-REQ-034 | Ignore inputs while open | IVAN | LUISA | Pending |
| VEH-REQ-037 | Manual opening | IVAN | LUISA | Pending |
| VEH-REQ-043 | Unrecorded card rejected | ALEXIS | IVAN | Pending |
| VEH-REQ-044 | Ignore inputs without vehicle | ALEXIS | IVAN | Pending |
| VEH-REQ-045 | Card recording | IVAN, LUISA | LUISA, ALEXIS | Pending |
| VEH-REQ-046 | Card already on reader | IVAN, ALEXIS | LUISA, IVAN | Pending |
| VEH-REQ-047 | Reader health check | IVAN | LUISA | Pending |

---

## 6. Integrated test (all three members)

Use `Tools/monitor.py` and a stopwatch. Set `CLOSE_DELAY_MS` back to 15000 before testing 028.

| # | Scenario | How | Expected | Reqs |
|---|---|---|---|---|
| 1 | Reset | Reset 5 times | Servo 1000 µs, red LED | 033, 021 |
| 2 | Card without vehicle | Place a card, switch released | No decision | 044 |
| 3 | Vehicle waiting | Hold the switch | Yellow LED, barrier closed | 001, 015, 017 |
| 4 | Resident | Clock at 0, 6, 12, 23 + resident card | Opens, green LED | 002, 004, 008, 010 |
| 5 | Visitor | Clock at 7, 12, 21 → opens; 0, 6, 22, 23 → rejected | Red blinks 2 s on rejection | 005, 006, 011 |
| 6 | Delivery button | Clock at 8, 12, 17 → opens; 0, 7, 18, 23 → rejected | As specified | 018, 019 |
| 7 | Emergency button | Clock at 0, 6, 22 | Opens | 007 |
| 8 | Unrecorded card | 4 times | Rejected | 043 |
| 9 | Lockout | 3 rejections, then visitor in hours, then resident | Visitor rejected (lockout), resident authorized; visitor authorized after 30 s | 031 |
| 10 | Car passing | Hold switch 20 s with barrier open, then release | Stays open; closes 15 ± 0.5 s after release | 028, 029 |
| 11 | Inputs while open | Card and buttons with barrier open | No new decision | 034 |
| 12 | Card already on reader | Place card, then press switch; leave card | One decision only | 046 |
| 13 | Card recording | Record R and V cards | Monitor shows RESIDENTE / VISITANTE | 045 |
| 14 | Clock | `CLOCK_START_HOUR 6`, `CLOCK_SPEED 60` | 7:00 after 60 s | 003 |
| 15 | Decision time | 10 identifications | ≤ 2 s each | 027 |
| 16 | Reader lost | Power-on with RC522 disconnected, then connect | 3 LEDs blink at start; reader detected later | 047 |
| 17 | No power | Lift the barrier by hand 3 times | Opens without tools | 037 |
| 18 | Board | Photo | STM32F103C8T6 | 024 |

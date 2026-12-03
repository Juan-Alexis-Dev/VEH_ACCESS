# VEH — Conexiones del circuito

Blue Pill STM32F103C8T6. Los nombres de pin son los impresos en la placa (`A0`, `B8`, `3.3`, `G`).
Todas las tierras (G y GND) van unidas en un riel común. Solo el servo usa 5 V; todo lo demás va a 3.3 V.

## 1. Resumen por pin de la Blue Pill

| Pin | Se conecta a | Tipo |
|---|---|---|
| A0 | Servo SG90, cable naranja (señal) | Salida PWM |
| A1 | Potenciómetro, pata central (opcional, solo si `CLOCK_USE_POT = 1`) | Entrada analógica |
| A2 | USB-Serial RX (opcional) | Salida terminal |
| A3 | USB-Serial TX (opcional) | Entrada terminal |
| A8 | Microinterruptor, terminal NO | Entrada (auto presente) |
| B0 | LED verde, pata larga | Salida |
| B1 | LED rojo, pata larga | Salida |
| B3 | RC522 SCK | SPI (reloj) |
| B4 | RC522 MISO | SPI (entrada) |
| B5 | RC522 MOSI | SPI (salida) |
| B6 | RC522 SDA | Salida (selección) |
| B8 | Botón REPARTIDOR | Entrada |
| B10 | LED amarillo, pata larga | Salida |
| B11 | Buzzer activo + (opcional) | Salida |
| B13 | RC522 RST | Salida |
| B14 | Botón EMERGENCIA | Entrada |
| 3.3 | Riel de 3.3 V | Alimentación |
| G | Riel GND (todas las tierras) | Tierra |

A4, A5, A6, A7, B12 y B15 no se usan: A4–A7 y B12 no funcionan y B15 está unido con A8 en nuestra Blue Pill. Por eso el RC522 va en B3–B6 y el botón REPARTIDOR en B8.

## 2. Alimentación

| Riel | Sale de | Lo usan |
|---|---|---|
| 3.3 V | Pin `3.3` de la Blue Pill | RC522, potenciómetro (si se usa) |
| GND | Pin `G` de la Blue Pill | Todo |
| 5 V | Módulo fuente de protoboard en 5 V (recomendado) o cable café del ST-LINK | Solo el servo |

- Si el servo usa el módulo fuente, el GND del módulo se une con la `G` de la Blue Pill.
- El micro-USB de la Blue Pill queda desconectado mientras el ST-LINK la alimenta.
- Los rieles de la protoboard están cortados a la mitad: une cada mitad que uses.

## 3. Cada pieza

### ST-LINK V2

| Cable | Va a |
|---|---|
| Verde (SWDIO) | `IO` del conector SWD |
| Naranja (SWCLK) | `CLK` del conector SWD |
| Amarillo (GND) | `G` del conector SWD |
| Rojo (3.3 V) | `3.3` del conector SWD |
| Café (5 V) | Riel de 5 V, solo si el servo no usa el módulo fuente |

### Servo SG90

| Cable | Va a |
|---|---|
| Naranja (señal) | A0 |
| Rojo | Riel 5 V |
| Café | Riel GND |
| Capacitor 100 µF (recomendado) | Pata larga a 5 V, franja a GND, junto al servo |

### Lector RFID RC522

| Pin del RC522 | Va a |
|---|---|
| SDA | B6 |
| SCK | B3 |
| MOSI | B5 |
| MISO | B4 |
| IRQ | Sin conectar |
| GND | Riel GND |
| RST | B13 |
| 3.3V | Riel 3.3 V (nunca a 5 V) |

Cables de menos de 20 cm.

### Microinterruptor 3A 250VAC

| Terminal | Va a |
|---|---|
| C (común) | Riel GND |
| NO (normalmente abierto) | A8 |
| NC (normalmente cerrado) | Sin conectar, sin tocar nada |

C y NO solo deben tener continuidad al presionar la palanca.

### Botones de entrada

| Botón | Una pata | Pata en diagonal |
|---|---|---|
| Repartidor | B8 | Riel GND |
| Emergencia | B14 | Riel GND |

Sin resistencias: el programa activa el pull-up interno de A8, B8 y B14.

### LEDs y buzzer

| Pieza | Pata larga / + | Pata corta / − |
|---|---|---|
| LED verde | B0 | Resistencia 220 Ω → GND |
| LED rojo | B1 | Resistencia 220 Ω → GND |
| LED amarillo | B10 | Resistencia 220 Ω → GND |
| Buzzer activo (opcional) | B11 | GND |

### Potenciómetro 10 kΩ (opcional)

Solo hace falta si en `Common/veh_config.h` pones `CLOCK_USE_POT 1`. Con el valor de fábrica (`0`) la hora la lleva el reloj por software y el potenciómetro puede quedar desconectado.

| Pata | Va a |
|---|---|
| Central | A1 |
| Un extremo | 3.3 |
| Otro extremo | GND |

Cada pata en una columna distinta: si dos comparten columna hay un corto entre 3.3 y GND y la placa se reinicia.

### USB-Serial TTL (opcional)

| Pin del adaptador | Va a |
|---|---|
| RX | A2 |
| TX | A3 |
| GND | G |
| VCC | Sin conectar (jumper en 3.3 V) |

## 4. Comprobaciones antes de encender

- [ ] Con todo apagado, entre 3.3 y G no suena continuidad.
- [ ] Con todo apagado, entre 5 V y GND no suena continuidad.
- [ ] El RC522 está en 3.3 V.
- [ ] Encendido: 3.3 V mide ~3.3 V y 5 V mide ~5 V.
- [ ] `python3 Tools/monitor.py` muestra la placa estable: `servo = 1000 us` fijo y la hora avanzando.

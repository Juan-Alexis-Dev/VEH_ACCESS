# VEH — Control de acceso vehicular (versión final, sin OLED)

## 1. Qué hace

1. El auto se para sobre el **microinterruptor** (PA8). Mientras está presionado, hay un auto enfrente.
2. Se identifica de una de estas formas:
   - **Tarjeta RFID** (RC522): la tarjeta trae grabado si es **RESIDENTE** o **VISITANTE**.
   - **Botón REPARTIDOR** (PB12) o **botón EMERGENCIA** (PB14), sin tarjeta.
3. Se decide con la **hora del potenciómetro** (PA1):

   | Usuario | Horario |
   |---|---|
   | Residente | Siempre |
   | Emergencia | Siempre |
   | Visitante | 7:00 a 21:59 |
   | Repartidor | 8:00 a 17:59 |
   | Tarjeta sin grabar | Nunca |

   Si hay 3 rechazos seguidos: **bloqueo de 30 s** (solo pasan residente y emergencia).
4. Si es válido, el servo sube. Se queda arriba mientras el microinterruptor siga presionado.
5. Cuando el microinterruptor se suelta, el servo **baja 15 s después** (si se vuelve a presionar antes, se cancela la cuenta).
6. Si el auto se va sin identificarse, no pasa nada. Las tarjetas o botones sin auto, o con la barrera abierta, se ignoran.

**LEDs:** verde = barrera abierta; rojo = barrera cerrada (parpadea 2 s al rechazar); amarillo = auto esperando (parpadea durante el bloqueo).
**Buzzer (opcional, PB11):** 1 s al rechazar, 5 s al iniciar un bloqueo.
**Mensajes:** salen por la terminal (USART2, 115200) en lugar de la pantalla OLED.

## 2. Carpetas

| Carpeta | Dueño | Archivos |
|---|---|---|
| `Common/` | ALEXIS | `veh_types.h` (tipos), `veh_config.h` (horarios, 15 s, pines lógicos) |
| `Access/` | ALEXIS | `access.c` (reglas y decisión), `lockout.c` (3 rechazos → 30 s), `hour_source.c` (potenciómetro) |
| `Barrier/` | IVAN | `presence.c` (microinterruptor), `servo.c`, `barrier.c` (sube/baja con 15 s), `rc522.c` (driver del lector), `tag_reader.c` (lee y graba tarjetas), `card_format.c` (qué se guarda en la tarjeta) |
| `Interface/` | LUISA | `buttons.c` (repartidor y emergencia), `indicators.c` (LEDs y buzzer), `terminal.c` (mensajes y teclas para grabar tarjetas) |
| `Core/` | IVAN | Código de CubeMX; `main.c` solo llama `_init()` y `_update()` |
| `Tests/` | todos | Pruebas en la PC: `make` |

Ya **no se usan**: OLED, comunicación con gateway, registro de eventos, botón de salida, tabla de UID y `USART1`/`I2C1`.

## 3. Cambios en `VEH.ioc` (avisar a IVAN)

Ya están hechos en el `.ioc` y en el código generado. Si alguien regenera con CubeMX, debe quedar así:

| Pin | Configuración | Etiqueta |
|---|---|---|
| PA0 | TIM2_CH1, PWM 50 Hz (sin cambio) | — |
| PA1 | ADC1_IN1 (sin cambio) | — |
| PA2 / PA3 | USART2 Asynchronous, 115200 8N1, **sin interrupción** | — |
| PA4 | GPIO_Output, nivel inicial **High** | `RC522_NSS` |
| PA5 / PA6 / PA7 | SPI1 Full-Duplex Master, prescaler 64 (1.125 MHz), CPOL Low, CPHA 1 Edge, NSS software | — |
| PA8 | GPIO_Input, **Pull-up** | `PRESENCE_SW` |
| PB0 / PB1 / PB10 / PB11 | GPIO_Output (sin cambio) | `LED_GREEN`, `LED_RED`, `LED_YELLOW`, `BUZZER` |
| PB12 | GPIO_Input, Pull-up | `BTN_DELIVERY` |
| PB13 | GPIO_Output, nivel inicial **High** | `RC522_RST` |
| PB14 | GPIO_Input, Pull-up | `BTN_EMERGENCY` |
| PA13 / PA14 | SWD (sin cambio) | — |

Se quitaron `I2C1` (PB6/PB7) y `USART1` (PA9/PA10).

## 4. Compilar, grabar y abrir la terminal

```bash
cd VEH
cmake --preset Debug
cmake --build --preset Debug
openocd -f interface/stlink.cfg -f target/stm32f1x.cfg -c "program build/Debug/VEH.elf verify reset exit"
```

Terminal (con el USB-Serial conectado, sección 5):

```bash
sudo usermod -aG dialout $USER      # solo la primera vez; luego cierra sesión y vuelve a entrar
screen /dev/ttyUSB0 115200          # para salir: Ctrl+A, luego k, luego y
```

Al arrancar debe salir `Lector RC522: OK (version 0x92)` (0x91 o 0x92 = original; 0x88, 0xB2 o 0x12 = clon, también sirve).
Si sale `NO RESPONDE`, revisa los cables del RC522 y presiona reset.

Pruebas en la PC (sin placa):

```bash
cd Tests
make
```

Resultado esperado: `test_access ... TODO OK`, `test_card ... TODO OK`, `test_system ... TODO OK`.

**CubeIDE (si alguien lo usa):** Project → Properties → C/C++ General → Paths and Symbols: agregar `Common`, `Access`, `Barrier`, `Interface` en *Includes* y en *Source Location*. Excluir `Tests/` de la compilación.

## 5. Conexiones

Se usan las etiquetas impresas en la Blue Pill (`A0`, `B12`, `3.3`, `G`, `5V`).
Lo que ya estaba armado en la placa principal **no se mueve**.

### 5.1 Placa principal (ya armado)

| Pieza | Pata | Va a |
|---|---|---|
| ST-LINK | SWDIO / SWCLK / GND / 3.3V (rojo) | IO / CLK / G / 3.3 del conector SWD |
| LED verde | pata larga | B0; pata corta → 220 Ω → G |
| LED rojo | pata larga | B1; pata corta → 220 Ω → G |
| LED amarillo | pata larga | B10; pata corta → 220 Ω → G |
| Potenciómetro | centro / extremos | A1 / 3.3 y G |
| Buzzer activo (opcional) | + / − | B11 / G |

### 5.2 Cables que van a la otra parte del circuito

Lleva **3 cables de alimentación** a la otra protoboard y úsalos como rieles. Recuerda que los rieles están cortados a la mitad: une cada mitad que uses.

| Riel en la otra protoboard | Sale de |
|---|---|
| 3.3 V | `3.3` de la Blue Pill |
| GND | `G` de la Blue Pill (**tierra común para todo**) |
| 5 V (solo servo) | café del ST-LINK (5.0 V) |

### 5.3 Otra parte del circuito

| Pieza | Pata | Va a |
|---|---|---|
| **Servo SG90** | naranja (señal) | **A0** |
| | rojo | riel 5 V |
| | café | riel GND |
| Capacitor 100 µF (recomendado) | pata larga / franja | 5 V / GND, junto al servo |
| **RC522** | SDA | **A4** |
| | SCK | **A5** |
| | MOSI | **A7** |
| | MISO | **A6** |
| | IRQ | sin conectar |
| | GND | riel GND |
| | RST | **B13** |
| | 3.3V | riel 3.3 V (**nunca a 5 V**) |
| **Microinterruptor** | C (COM) | riel GND |
| | NO | **A8** |
| | NC | sin conectar |
| **Botón REPARTIDOR** | una pata | **B12** |
| | pata en diagonal | riel GND |
| **Botón EMERGENCIA** | una pata | **B14** |
| | pata en diagonal | riel GND |

### 5.4 USB-Serial TTL (para la terminal)

| USB-Serial | Va a |
|---|---|
| RX | **A2** |
| TX | **A3** |
| GND | G |
| VCC / 5V / 3.3V | **sin conectar** (la placa se alimenta del ST-LINK) |

Pon el jumper del adaptador en **3.3 V**.

### 5.5 Comprobaciones con el multímetro

- **Microinterruptor:** en continuidad entre C y NO debe sonar **solo cuando está presionado**. Si suena suelto, usaste NC: cambia ese cable a la otra terminal.
- **Botones:** las patas en diagonal deben sonar solo al presionar.
- **Rieles:** 3.3 V contra GND debe medir ~3.3 V y 5 V contra GND ~5 V. Entre 3.3 V y GND **no** debe sonar continuidad.
- **Cables del RC522:** cortos (menos de 20 cm). Si el lector falla a veces, acórtalos.

El código usa la resistencia de pull-up interna, así que **no hace falta resistencia** en el microinterruptor ni en los botones.

## 6. Grabar las tarjetas (residente o visitante)

Las tarjetas del kit del RC522 (blanca y llavero azul) son **MIFARE Classic 1K**. Cada una tiene memoria y el programa guarda el tipo en el **bloque 4**:

| Bytes del bloque 4 | Contenido |
|---|---|
| 0–2 | `V` `E` `H` (firma: dice que es una tarjeta del proyecto) |
| 3 | `R` = residente, `V` = visitante |
| 4–15 | 0 |

Se usa la llave de fábrica (`FF FF FF FF FF FF`) y **no se cambian las llaves**, así que las tarjetas se pueden volver a grabar o borrar cuando quieras.

**Pasos (con la terminal abierta):**

1. Presiona la tecla **`r`** (residente) o **`v`** (visitante). Sale `[GRABAR] Acerca la tarjeta...`.
2. Acerca la tarjeta al lector y déjala quieta 1 s.
3. Debe salir `[GRABAR] Tarjeta XXXXXXXX lista`. Si sale `ERROR`, repite.
4. Retírala, espera 2 s y vuelve a acercarla: debe salir `Tarjeta XXXXXXXX: RESIDENTE` (o `VISITANTE`).
5. Marca la tarjeta con cinta o plumón (R / V) para no confundirlas.

Otras teclas: **`b`** borra una tarjeta (queda como `SIN GRABAR`), **`x`** cancela, **`h`** muestra la ayuda y el estado del lector.

Sugerencia: graba 1 tarjeta como residente, 1 como visitante y deja otra sin grabar para probar el rechazo.

## 7. Prueba en la placa

| # | Qué haces | Qué debe pasar |
|---|---|---|
| 1 | Reset | Servo abajo, LED rojo, terminal: `Barrera CERRADA` |
| 2 | Acercas tarjeta sin presionar el microinterruptor | `(ignorada: no hay auto...)`, no abre |
| 3 | Presionas y mantienes el microinterruptor | LED amarillo, `Auto detectado` |
| 4 | Tarjeta residente (cualquier hora) | Verde, servo arriba, `ACCESO AUTORIZADO` |
| 5 | Mantienes el microinterruptor 20 s | Sigue arriba |
| 6 | Lo sueltas | `baja en 15 s`, a los 15 s baja y LED rojo |
| 7 | Lo sueltas y lo vuelves a presionar antes de 15 s | `se cancela el cierre` |
| 8 | Visitante con la hora en 23 | Rojo parpadea, `fuera de horario` |
| 9 | Visitante con la hora en 12 | Abre |
| 10 | Botón REPARTIDOR a las 18 / a las 8 | Rechaza / abre |
| 11 | Botón EMERGENCIA a cualquier hora | Abre |
| 12 | Tarjeta sin grabar 3 veces | `BLOQUEO de 30 s`, amarillo parpadea; visitante rechazado; residente sí pasa |

## 8. Commits sugeridos (cada quien en su carpeta)

- ALEXIS: `REFACTOR: reglas de acceso con tarjetas grabadas y botones de repartidor y emergencia`
- IVAN: `FEAT: lector RC522 por SPI1, microinterruptor en PA8 y cierre 15 s despues de soltarlo`
- IVAN: `REFACTOR: quitar I2C1 y USART1 del VEH.ioc`
- LUISA: `FEAT: mensajes en terminal y botones de repartidor y emergencia`
- Todos: `TEST: pruebas en PC del sistema completo`
- `DOCS: guia de armado y grabado de tarjetas`

No subir `build/` ni los ejecutables de `Tests/`.

#!/usr/bin/env python3
"""Muestra en vivo lo que pasa dentro de la Blue Pill, sin detener el programa.

Uso (desde la carpeta del proyecto, con el ST-LINK conectado):
    python3 Tools/monitor.py
Salir: Ctrl+C
"""
import socket
import subprocess
import sys
import time

ELF = "build/Debug/VEH.elf"

USERS = ["SIN GRABAR", "RESIDENTE", "VISITANTE", "REPARTIDOR", "EMERGENCIA"]
RESULTS = ["PENDIENTE", "AUTORIZADO", "RECHAZADO"]
REASONS = ["", "tarjeta sin grabar", "fuera de horario", "bloqueo"]
CARD_REQ = ["", "grabar RESIDENTE", "grabar VISITANTE", "borrar"]

VARS = ["vehicle_present", "barrier_state", "close_pending", "reference_hour",
        "user_type", "access_result", "reject_reason", "access_decision_count",
        "is_locked_out", "rc522_found", "rc522_version", "tag_read_count",
        "tag_user_type", "btn_delivery_count", "btn_emergency_count", "card_write_mode",
        "clock_hour", "clock_minute", "tag_in_field", "rc522_reinit_count"]

TIM2_CCR1 = 0x40000034   # pulso del servo en microsegundos
GPIOA_IDR = 0x40010808   # nivel real de los pines A
GPIOB_IDR = 0x40010C08   # nivel real de los pines B


def symbols():
    """Direccion y tamano de cada variable, sacados del .elf."""
    out = subprocess.run(["arm-none-eabi-nm", "-S", ELF], capture_output=True, text=True)
    if out.returncode != 0:
        sys.exit(f"No encontre {ELF}. Compila primero: cmake --build --preset Debug")
    table = {}
    for line in out.stdout.splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[3] in VARS:
            table[parts[3]] = (int(parts[0], 16), int(parts[1], 16))
    missing = [v for v in VARS if v not in table]
    if missing:
        sys.exit(f"Faltan variables en el .elf: {missing}")
    return table


class ReadError(Exception):
    """La placa no contesto a una lectura (por ejemplo, se estaba reiniciando)."""


class OpenOCD:
    """Habla con openocd por su puerto TCL (6666)."""

    def __init__(self):
        self.proc = subprocess.Popen(
            ["openocd", "-f", "interface/stlink.cfg", "-f", "target/stm32f1x.cfg"],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(30):
            try:
                self.sock = socket.create_connection(("localhost", 6666), timeout=2)
                return
            except OSError:
                time.sleep(0.2)
        self.proc.kill()
        sys.exit("openocd no arranco. Revisa que el ST-LINK este conectado y que no haya otro openocd abierto.")

    def cmd(self, text):
        self.sock.sendall(text.encode() + b"\x1a")
        data = b""
        while not data.endswith(b"\x1a"):
            chunk = self.sock.recv(4096)
            if not chunk:
                raise ConnectionError("se perdio la conexion con openocd")
            data += chunk
        return data[:-1].decode().strip()

    def read(self, addr, size):
        width = {1: 8, 2: 16, 4: 32}[size]
        value = self.cmd(f"read_memory 0x{addr:08x} {width} 1")
        try:
            return int(value.split()[0], 0)
        except (ValueError, IndexError):
            raise ReadError(value)

    def close(self):
        try:
            self.sock.close()
        finally:
            self.proc.terminate()


def pick(names, i):
    return names[i] if 0 <= i < len(names) else f"?({i})"


def snapshot(ocd, table):
    v = {name: ocd.read(addr, size) for name, (addr, size) in table.items()}
    v["servo_us"] = ocd.read(TIM2_CCR1, 4)
    pa = ocd.read(GPIOA_IDR, 4)
    pb = ocd.read(GPIOB_IDR, 4)
    v["pin_a8"] = (pa >> 8) & 1
    v["pin_b8"] = (pb >> 8) & 1
    v["pin_b14"] = (pb >> 14) & 1
    return v


def describe(v):
    barrera = "ABIERTA" if v["barrier_state"] == 1 else "CERRADA"
    if v["close_pending"]:
        barrera += " (bajando pronto)"
    ultima = f"#{v['access_decision_count']} {pick(USERS, v['user_type'])} {pick(RESULTS, v['access_result'])}"
    if v["access_result"] == 2:
        ultima += f" ({pick(REASONS, v['reject_reason'])})"
    lector = f"OK 0x{v['rc522_version']:02X}" if v["rc522_found"] else f"NO CONTESTA 0x{v['rc522_version']:02X}"
    if v["rc522_reinit_count"]:
        lector += f" (reiniciado {v['rc522_reinit_count']} veces)"
    lines = [
        f"Auto (microinterruptor): {'SI' if v['vehicle_present'] else 'no'}   [pin A8 = {v['pin_a8']}]",
        f"Barrera: {barrera}   servo = {v['servo_us']} us",
        f"Hora (reloj por software): {v['clock_hour']}:{v['clock_minute']:02d}",
        f"Ultima decision: {ultima}",
        f"Bloqueo: {'SI' if v['is_locked_out'] else 'no'}",
        f"Botones: repartidor {v['btn_delivery_count']} veces [B8={v['pin_b8']}], "
        f"emergencia {v['btn_emergency_count']} veces [B14={v['pin_b14']}]",
        f"Lector RC522: {lector}   tarjetas leidas: {v['tag_read_count']} "
        f"(ultima: {pick(USERS, v['tag_user_type'])})   tarjeta en el lector: {'SI' if v['tag_in_field'] else 'no'}",
    ]
    if v["card_write_mode"]:
        lines.append(f"Modo grabar: {pick(CARD_REQ, v['card_write_mode'])} - acerca la tarjeta")
    return lines


def main():
    table = symbols()
    ocd = OpenOCD()
    print("Leyendo la Blue Pill en vivo. Solo se imprime cuando algo cambia. Ctrl+C para salir.\n")
    last = None
    try:
        while True:
            try:
                lines = describe(snapshot(ocd, table))
            except ReadError:
                lines = ["(no se pudo leer: la placa se estaba reiniciando o perdio contacto)"]
            if lines != last:
                print(time.strftime("[%H:%M:%S]"))
                for line in lines:
                    print("  " + line)
                print()
                last = lines
            time.sleep(0.2)
    except KeyboardInterrupt:
        print("Fin.")
    except ConnectionError as e:
        print(f"Error: {e}")
    finally:
        ocd.close()


if __name__ == "__main__":
    main()

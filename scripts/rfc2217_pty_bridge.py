#!/usr/bin/env python3
"""Ponte bidirecional RFC2217 (TCP localhost:4000) <-> PTY POSIX para UART1 do Wokwi."""

import os
import select
import signal
import sys
import time
import serial

running = True


def _stop(_sig, _frame):
    global running
    running = False


def main() -> int:
    if len(sys.argv) < 3:
        print("Uso: rfc2217_pty_bridge.py <pty_path> <port>", file=sys.stderr)
        return 2

    pty_path = sys.argv[1]
    tcp_port = int(sys.argv[2])
    url = f"rfc2217://127.0.0.1:{tcp_port}"

    signal.signal(signal.SIGINT, _stop)
    signal.signal(signal.SIGTERM, _stop)

    # Aguarda o Wokwi CLI abrir o servidor RFC2217
    ser_net = None
    for _ in range(150):
        if not running:
            return 0
        try:
            ser_net = serial.serial_for_url(url, baudrate=921600, timeout=0.05)
            break
        except Exception:
            time.sleep(0.1)

    if ser_net is None:
        print(f"[BRIDGE] Timeout aguardando servidor RFC2217 em {url}", file=sys.stderr)
        return 1

    pty_fd = os.open(pty_path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    print(f"[BRIDGE] Conectado: {url} <-> {pty_path}", flush=True)

    try:
        while running:
            rlist, _, _ = select.select([pty_fd], [], [], 0.01)
            if pty_fd in rlist:
                try:
                    tx = os.read(pty_fd, 256)
                    if tx:
                        ser_net.write(tx)
                except BlockingIOError:
                    pass

            waiting = ser_net.in_waiting
            rx = ser_net.read(waiting if waiting > 0 else 1)
            if rx:
                os.write(pty_fd, rx)
    except (OSError, serial.SerialException):
        pass
    finally:
        os.close(pty_fd)
        ser_net.close()

    return 0


if __name__ == "__main__":
    sys.exit(main())
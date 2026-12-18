#!/usr/bin/env python3
"""
SmartShunt Telemetry Bridge UDP listener - quick bench test for the telemetry stream.

Usage:
    python udp_listener.py            # listen on 0.0.0.0:5000
    python udp_listener.py --port 5001

Prints each JSON packet with decoded engineering units.
"""
import argparse
import json
import socket
from datetime import datetime


def to_num(v, scale=1.0):
    try:
        return float(v) / scale
    except (TypeError, ValueError):
        return float("nan")


def main():
    ap = argparse.ArgumentParser(description="SmartShunt Telemetry Bridge UDP listener")
    ap.add_argument("--bind", default="0.0.0.0", help="Local address to bind")
    ap.add_argument("--port", type=int, default=5000, help="UDP port (default 5000)")
    args = ap.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
    sock.bind((args.bind, args.port))
    print(f"Listening for SmartShunt telemetry on {args.bind}:{args.port} ...")

    while True:
        payload, (src, _) = sock.recvfrom(2048)
        ts = datetime.now().strftime("%H:%M:%S")
        try:
            d = json.loads(payload.decode("utf-8", errors="replace"))
        except json.JSONDecodeError:
            print(f"[{ts}] {src} RAW: {payload!r}")
            continue

        print(
            f"[{ts}] {src} | "
            f"A: {to_num(d.get('VA'), 1000):6.2f} V {to_num(d.get('IA'), 1000):7.2f} A "
            f"{to_num(d.get('SOCA'), 10):5.1f} % | "
            f"B: {to_num(d.get('VB'), 1000):6.2f} V {to_num(d.get('IB'), 1000):7.2f} A "
            f"{to_num(d.get('SOCB'), 10):5.1f} %"
        )


if __name__ == "__main__":
    main()

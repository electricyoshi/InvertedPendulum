#!/usr/bin/env python3
import argparse
import time
import sys


def main() -> int:
    try:
        import serial
    except ImportError:
        print("pyserial is required. Install with: pip install pyserial", file=sys.stderr)
        return 1

    parser = argparse.ArgumentParser(description="Send one command to firmware shell")
    parser.add_argument("--port", required=True, help="COM port")
    parser.add_argument("--baud", type=int, default=115200, help="baud rate")
    parser.add_argument("--timeout", type=float, default=2.0, help="response timeout in seconds")
    parser.add_argument("command", help="command text to send")
    args = parser.parse_args()

    ser = serial.Serial(args.port, baudrate=args.baud, timeout=0.2, write_timeout=1.0)
    try:
        ser.reset_input_buffer()
        ser.write((args.command.strip() + "\n").encode("ascii"))
        ser.flush()

        deadline = time.time() + args.timeout
        while time.time() < deadline:
            raw = ser.readline()
            if not raw:
                continue
            line = raw.decode("ascii", errors="replace").strip()
            if not line:
                continue
            print(line)
            return 0

        print("Timeout waiting for response", file=sys.stderr)
        return 2
    finally:
        ser.close()


if __name__ == "__main__":
    raise SystemExit(main())

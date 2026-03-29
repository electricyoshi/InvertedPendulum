#!/usr/bin/env python3
import argparse
import datetime as dt
import sys


def main() -> int:
    try:
        import serial
    except ImportError:
        print("pyserial is required. Install with: pip install pyserial", file=sys.stderr)
        return 1

    parser = argparse.ArgumentParser(description="Simple USB CDC monitor")
    parser.add_argument("--port", required=True, help="COM port (example: COM7)")
    parser.add_argument("--baud", type=int, default=115200, help="baud rate")
    parser.add_argument("--timestamp", action="store_true", help="prefix lines with timestamp")
    args = parser.parse_args()

    ser = serial.Serial(args.port, baudrate=args.baud, timeout=0.25)
    print(f"Connected to {args.port} @ {args.baud}")
    print("Press Ctrl+C to stop")

    try:
        while True:
            raw = ser.readline()
            if not raw:
                continue
            line = raw.decode("ascii", errors="replace").rstrip()
            if args.timestamp:
                ts = dt.datetime.now().strftime("%H:%M:%S.%f")[:-3]
                print(f"[{ts}] {line}")
            else:
                print(line)
    except KeyboardInterrupt:
        pass
    finally:
        ser.close()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())

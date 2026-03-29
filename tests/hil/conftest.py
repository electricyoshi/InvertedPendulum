import os
import time
from typing import Callable, List, Tuple

import pytest

try:
    import serial
except ImportError:  # pragma: no cover - handled by skip
    serial = None


@pytest.fixture(scope="session")
def serial_port():
    if serial is None:
        pytest.skip("pyserial is not installed")

    port = os.getenv("PENDULUM_SERIAL_PORT")
    if not port:
        pytest.skip("Set PENDULUM_SERIAL_PORT for HIL tests")

    baud = int(os.getenv("PENDULUM_BAUD", "115200"))
    timeout = float(os.getenv("PENDULUM_TIMEOUT_S", "0.25"))

    ser = serial.Serial(port=port, baudrate=baud, timeout=timeout, write_timeout=1.0)
    time.sleep(2.0)
    ser.reset_input_buffer()
    ser.reset_output_buffer()

    yield ser

    ser.close()


@pytest.fixture
def round_trip() -> Callable:
    def _round_trip(ser, command: str, timeout_s: float = 2.0) -> Tuple[str, List[str]]:
        ser.write((command.strip() + "\n").encode("ascii"))
        ser.flush()

        deadline = time.time() + timeout_s
        lines: List[str] = []

        while time.time() < deadline:
            raw = ser.readline()
            if not raw:
                continue
            line = raw.decode("ascii", errors="replace").strip()
            if not line:
                continue
            lines.append(line)

            if line.startswith(("OK", "ERR", "STATUS")):
                return line, lines

        raise AssertionError(f"No response for command '{command}'. Seen lines: {lines}")

    return _round_trip

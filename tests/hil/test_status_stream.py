import pytest

from tests.hil.status_parser import parse_status_line


@pytest.mark.hil
def test_status_contains_required_fields(serial_port, round_trip) -> None:
    line, _ = round_trip(serial_port, "status")
    fields = parse_status_line(line)

    required = [
        "armed",
        "running",
        "fault",
        "imu",
        "kp",
        "ki",
        "kd",
        "loop_hz",
        "angle_deg",
        "pwm",
        "period_us",
        "mean_us",
        "max_jitter_us",
        "missed",
    ]
    for key in required:
        assert key in fields

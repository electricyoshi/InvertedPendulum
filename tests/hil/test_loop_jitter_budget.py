import pytest

from tests.hil.status_parser import parse_status_line


@pytest.mark.hil
def test_loop_jitter_budget(serial_port, round_trip) -> None:
    line, _ = round_trip(serial_port, "status")
    fields = parse_status_line(line)

    mean_us = float(fields["mean_us"])
    if mean_us == 0:
        pytest.skip("Loop timing metrics are not initialized yet")

    max_jitter_us = float(fields["max_jitter_us"])
    missed = int(fields["missed"])

    assert abs(mean_us - 20000.0) <= 5000.0
    assert max_jitter_us <= 4000.0
    assert missed == 0

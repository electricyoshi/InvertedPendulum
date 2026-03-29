import pytest


@pytest.mark.hil
def test_ping(serial_port, round_trip) -> None:
    line, _ = round_trip(serial_port, "ping")
    assert line == "OK pong"


@pytest.mark.hil
def test_echo(serial_port, round_trip) -> None:
    line, _ = round_trip(serial_port, "echo hello")
    assert line == "OK hello"

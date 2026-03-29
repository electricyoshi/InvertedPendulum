import pytest

from tests.reference.command_parser import Limits, Runtime, Status, process_line


@pytest.mark.unit
def test_ping_command() -> None:
    runtime = Runtime()
    limits = Limits()
    status = Status()
    assert process_line(runtime, limits, status, "ping") == "OK pong"


@pytest.mark.unit
def test_status_format_contains_contract_keys() -> None:
    runtime = Runtime()
    limits = Limits()
    status = Status()
    out = process_line(runtime, limits, status, "status")
    assert out.startswith("STATUS ")
    for key in ["armed=", "running=", "fault=", "kp=", "ki=", "kd=", "loop_hz=", "missed="]:
        assert key in out


@pytest.mark.unit
def test_set_loop_rejects_out_of_range_values() -> None:
    runtime = Runtime()
    limits = Limits()
    status = Status()
    assert process_line(runtime, limits, status, "set loop_hz 1000") == "ERR loop_hz_out_of_range"


@pytest.mark.unit
def test_motor_requires_arm() -> None:
    runtime = Runtime()
    limits = Limits()
    status = Status()
    assert process_line(runtime, limits, status, "motor 0.2") == "ERR not_armed"


@pytest.mark.unit
def test_arm_then_motor_accepts_valid_range() -> None:
    runtime = Runtime()
    limits = Limits()
    status = Status()
    assert process_line(runtime, limits, status, "arm") == "OK armed"
    assert process_line(runtime, limits, status, "motor -0.25") == "OK motor=-0.250"

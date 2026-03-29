import pytest

from tests.reference.control_models import (
    ControlConfig,
    ControlInput,
    ControlState,
    PidGains,
    control_step,
)


@pytest.mark.unit
def test_pid_output_is_monotonic_for_decreasing_angle_error() -> None:
    cfg = ControlConfig(
        loop_hz=50.0,
        output_limit=1.0,
        gains=PidGains(kp=1.0, ki=0.0, kd=0.0, integral_limit=10.0),
    )
    state = ControlState()

    outputs = [
        control_step(ControlInput(angle_rad=0.5), state, cfg),
        control_step(ControlInput(angle_rad=0.2), state, cfg),
        control_step(ControlInput(angle_rad=0.0), state, cfg),
        control_step(ControlInput(angle_rad=-0.2), state, cfg),
    ]

    assert outputs[0] < outputs[1] < outputs[2] < outputs[3]


@pytest.mark.unit
def test_pid_output_respects_limit() -> None:
    cfg = ControlConfig(
        loop_hz=50.0,
        output_limit=0.25,
        gains=PidGains(kp=500.0, ki=12.0, kd=0.0, integral_limit=255.0),
    )
    state = ControlState()
    out = control_step(ControlInput(angle_rad=1.0), state, cfg)
    assert out == pytest.approx(-0.25)


@pytest.mark.unit
def test_integral_term_clamps() -> None:
    cfg = ControlConfig(
        loop_hz=50.0,
        output_limit=1.0,
        gains=PidGains(kp=0.0, ki=1.0, kd=0.0, integral_limit=0.2),
    )
    state = ControlState()

    for _ in range(200):
        control_step(ControlInput(angle_rad=-1.0), state, cfg)

    assert state.integral == pytest.approx(0.2)

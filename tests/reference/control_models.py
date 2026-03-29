from dataclasses import dataclass


@dataclass
class PidGains:
    kp: float
    ki: float
    kd: float
    integral_limit: float


@dataclass
class ControlConfig:
    loop_hz: float
    output_limit: float
    gains: PidGains


@dataclass
class ControlInput:
    angle_rad: float
    setpoint_rad: float = 0.0


@dataclass
class ControlState:
    previous_error: float = 0.0
    integral: float = 0.0


def clamp(value: float, low: float, high: float) -> float:
    return max(low, min(high, value))


def control_step(control_input: ControlInput, state: ControlState, cfg: ControlConfig) -> float:
    dt = 1.0 / cfg.loop_hz
    error = control_input.setpoint_rad - control_input.angle_rad
    state.integral = clamp(
        state.integral + (error * dt),
        -cfg.gains.integral_limit,
        cfg.gains.integral_limit,
    )
    derivative = (error - state.previous_error) / dt
    output = (
        (cfg.gains.kp * error)
        + (cfg.gains.ki * state.integral)
        + (cfg.gains.kd * derivative)
    )
    state.previous_error = error
    return clamp(output, -cfg.output_limit, cfg.output_limit)


@dataclass
class FallDetectorConfig:
    fall_angle_deg: float = 50.0
    recover_angle_deg: float = 10.0
    fall_count_threshold: int = 10
    recover_count_threshold: int = 10


@dataclass
class FallDetectorState:
    fall_counter: int = 0
    recover_counter: int = 0
    fallen: bool = False


def fall_detector_update(state: FallDetectorState, cfg: FallDetectorConfig, angle_deg: float) -> bool:
    abs_angle = abs(angle_deg)

    if abs_angle > cfg.fall_angle_deg:
        state.fall_counter = min(state.fall_counter + 1, cfg.fall_count_threshold)
        state.recover_counter = 0
        if state.fall_counter >= cfg.fall_count_threshold:
            state.fallen = True
    elif abs_angle < cfg.recover_angle_deg:
        state.recover_counter = min(state.recover_counter + 1, cfg.recover_count_threshold)
        if state.recover_counter >= cfg.recover_count_threshold:
            state.fallen = False
            state.fall_counter = 0
    else:
        state.fall_counter = 0
        state.recover_counter = 0

    return state.fallen

from dataclasses import dataclass


@dataclass
class Limits:
    min_gain: float = -2000.0
    max_gain: float = 2000.0
    min_loop_hz: float = 20.0
    max_loop_hz: float = 400.0
    min_motor_duty: float = -1.0
    max_motor_duty: float = 1.0


@dataclass
class Runtime:
    armed: bool = False
    kp: float = 500.0
    ki: float = 12.0
    kd: float = 0.0
    loop_hz: float = 50.0
    manual_motor: float = 0.0


@dataclass
class Status:
    imu_ready: bool = False
    armed: bool = False
    running: bool = False
    fault: bool = False
    kp: float = 500.0
    ki: float = 12.0
    kd: float = 0.0
    loop_hz: float = 50.0
    angle_deg: float = 0.0
    pwm: float = 0.0
    period_us: int = 20000
    mean_us: int = 20000
    max_jitter_us: int = 0
    missed: int = 0


def format_status(status: Status) -> str:
    return (
        "STATUS "
        f"armed={int(status.armed)} "
        f"running={int(status.running)} "
        f"fault={int(status.fault)} "
        f"imu={int(status.imu_ready)} "
        f"kp={status.kp:.3f} "
        f"ki={status.ki:.3f} "
        f"kd={status.kd:.3f} "
        f"loop_hz={status.loop_hz:.3f} "
        f"angle_deg={status.angle_deg:.3f} "
        f"pwm={status.pwm:.3f} "
        f"period_us={status.period_us} "
        f"mean_us={status.mean_us} "
        f"max_jitter_us={status.max_jitter_us} "
        f"missed={status.missed}"
    )


def process_line(runtime: Runtime, limits: Limits, status: Status, line: str) -> str:
    text = line.strip()
    if not text:
        return "ERR empty"

    if text == "help":
        return (
            "OK commands: help ping echo status arm disarm clear_fault "
            "set <kp|ki|kd|loop_hz> <value> motor <duty>"
        )
    if text == "ping":
        return "OK pong"
    if text == "status":
        return format_status(status)
    if text == "arm":
        runtime.armed = True
        return "OK armed"
    if text == "disarm":
        runtime.armed = False
        runtime.manual_motor = 0.0
        return "OK disarmed"
    if text == "clear_fault":
        runtime.armed = False
        runtime.manual_motor = 0.0
        return "OK fault_cleared"
    if text.startswith("echo "):
        return f"OK {text[5:]}"

    parts = text.split()
    if len(parts) == 3 and parts[0] == "set":
        key = parts[1]
        try:
            value = float(parts[2])
        except ValueError:
            return "ERR bad_number"

        if key == "kp":
            if not (limits.min_gain <= value <= limits.max_gain):
                return "ERR kp_out_of_range"
            runtime.kp = value
            return f"OK kp={value:.3f}"
        if key == "ki":
            if not (limits.min_gain <= value <= limits.max_gain):
                return "ERR ki_out_of_range"
            runtime.ki = value
            return f"OK ki={value:.3f}"
        if key == "kd":
            if not (limits.min_gain <= value <= limits.max_gain):
                return "ERR kd_out_of_range"
            runtime.kd = value
            return f"OK kd={value:.3f}"
        if key == "loop_hz":
            if not (limits.min_loop_hz <= value <= limits.max_loop_hz):
                return "ERR loop_hz_out_of_range"
            runtime.loop_hz = value
            return f"OK loop_hz={value:.3f}"
        return "ERR unknown_set_key"

    if len(parts) == 2 and parts[0] == "motor":
        try:
            duty = float(parts[1])
        except ValueError:
            return "ERR bad_number"
        if not runtime.armed:
            return "ERR not_armed"
        if not (limits.min_motor_duty <= duty <= limits.max_motor_duty):
            return "ERR motor_out_of_range"
        runtime.manual_motor = duty
        return f"OK motor={duty:.3f}"

    return "ERR unknown_command"

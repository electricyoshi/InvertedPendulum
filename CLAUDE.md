# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

Embedded firmware for a self-balancing inverted pendulum on a **Renesas R7FA4M1AB3CFM (RA4M1, ARM Cortex-M4)** MCU. Uses a LSM6DSOX IMU for angle sensing, a TPM8837C motor driver via PWM, and a USB CDC serial command shell. Currently runs as a synchronous super-loop; FreeRTOS task templates exist and will be enabled once Renesas FSP is integrated.

## Build & Flash

Requires `E2STUDIO_CLI` environment variable pointing to the e2 studio executable.

```powershell
# Build (matches VSCode task "fw: build")
tools/build/build_firmware.ps1 -Workspace ".e2studio-workspace" -Project "InvertedPendulumRA" -Configuration "Debug"
# Output: firmware/build/Debug/InvertedPendulumRA.elf

# Flash via USB bootloader (preferred)
# Use VSCode task: "fw: flash usb"

# Flash via SWD (fallback, requires J-Link or OpenOCD)
# Use VSCode task: "fw: flash swd"
```

## Serial Monitor

```bash
python tools/serial/monitor.py --port COM7 --baud 115200 --timestamp
```

## Tests

```bash
pip install -r tests/requirements.txt

# Unit tests (host-only, no board required)
python -m pytest -m unit

# Hardware-in-the-loop tests (requires board connected, COM port set)
PENDULUM_SERIAL_PORT=COM7 python -m pytest -m hil

# Single test file
python -m pytest tests/unit/test_pid.py
```

Unit tests cover PID logic, fall detector state transitions, and command parsing. HIL tests exercise USB CDC echo/ping, status streaming, and loop jitter budgets. Reference Python implementations of control laws live in `tests/reference/` for cross-validation.

## Architecture

### Control Flow

`main.c` runs a deterministic super-loop at a configurable rate (default 50 Hz). Each iteration:
1. Consumes pending timer ticks from `isr_timer_trigger`
2. Reads IMU angle via `imu_lsm6dsox`
3. Runs PID via `control_pid` → outputs signed duty cycle (−1.0 to +1.0)
4. Sends duty cycle to `motor_tpm8837`
5. Processes any pending USB CDC commands

### State Machine

`app_state_machine.c` manages: `BOOT → IDLE ↔ ARMED ↔ RUNNING`, all transitioning to `FAULT` on error. The motor is only powered in ARMED/RUNNING states.

### Hardware Abstraction

`firmware/platform/fsp/fsp_shim.c` is the **single integration point** for Renesas FSP hardware calls (GPIO, PWM, I2C, USB CDC, timers). All driver code calls through this shim — fill in `fsp_shim.c` with actual FSP API calls to complete the bring-up.

### Key Module Boundaries

| Module | Location | Role |
|--------|----------|------|
| PID controller | `firmware/control/control_pid.c` | Core algorithm; input: angle error, output: ±1.0 duty |
| Fall detector | `firmware/control/fall_detector.c` | Hysteresis-based; latches fault when `\|angle\| > 50°` |
| Scheduler stats | `firmware/control/control_scheduler.c` | Jitter tracking, missed deadline counters |
| IMU driver | `firmware/drivers/imu_lsm6dsox/` | I2C reads, converts raw accel to angle in radians |
| Motor driver | `firmware/drivers/motor_tpm8837/` | PWM duty cycle and direction |
| USB console | `firmware/drivers/usb_cdc/` | Command parser; commands: `arm`, `disarm`, `set`, `status`, `motor`, `log` |
| FSP shim | `firmware/platform/fsp/fsp_shim.c` | HAL — stub implementations until FSP is generated |
| Debug log | `firmware/common/debug_log.c` | Per-category logging (CONTROL, IMU, STATE, COMMAND, TIMING); compiles to nothing if `DEBUG_LOG_ENABLED=0` |
| FreeRTOS tasks | `firmware/rtos/` | Templates for control, command, telemetry tasks — not yet active |

### Runtime Tuning via Console

Parameters adjustable at runtime via `set <param> <value>` command:

| Param | Default | Description |
|-------|---------|-------------|
| `kp` | 500.0 | PID proportional gain |
| `ki` | 12.0 | PID integral gain |
| `kd` | 0.0 | PID derivative gain |
| `loop_hz` | 50.0 | Control loop frequency |
| `fall_angle_deg` | 50.0 | Fall detection threshold |
| `recover_angle_deg` | 10.0 | Recovery threshold |

Compile-time defaults are in `firmware/app/app_config.h`.

## FSP Integration (Next Step)

The project compiles but hardware peripherals are stubbed. To enable real hardware:
1. Generate RA4M1 + FreeRTOS project in e2 studio / FSP configurator
2. Copy generated files into `firmware/platform/fsp/`
3. Implement all functions in `fsp_shim.c` using actual FSP API calls
4. Enable FreeRTOS task creation in the FSP startup path (`firmware/rtos/`)

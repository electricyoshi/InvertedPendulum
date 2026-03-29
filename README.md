# Inverted Pendulum Firmware

This repo now contains a professional FreeRTOS-oriented project skeleton for the Renesas `R7FA4M1AB3CFM` board.

## What is implemented

- Modular firmware layout under `firmware/` (app, BSP, drivers, control, RTOS glue, platform shims).
- USB text-shell command contract (`help`, `ping`, `echo`, `status`, `arm`, `disarm`, `set`, `motor`).
- Deterministic control-loop scaffold with timer trigger, control step, and timing/jitter tracking.
- IMU and motor driver interfaces with hardware abstraction points.
- VSCode tasks for build/flash/serial-monitor workflow.
- Pytest suite with host unit tests and optional HIL smoke tests.

## Bring-up workflow

1. Generate RA4M1 + FreeRTOS project in e2 studio.
2. Set `E2STUDIO_CLI` to your e2 studio executable path.
3. Integrate generated FSP files into `firmware/platform/fsp/`.
4. Replace `fsp_shim.c` stubs with actual FSP calls.
5. Run `fw: build` then `fw: flash usb` (fallback: `fw: flash swd`) from VSCode tasks.

## Python tests

```powershell
python -m pip install -r tests/requirements.txt
python -m pytest -m unit
python -m pytest -m hil
```

For HIL tests, set `PENDULUM_SERIAL_PORT` (and optional `PENDULUM_BAUD`).

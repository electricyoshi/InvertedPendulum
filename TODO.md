# TODO -- Deferred Tasks

Tasks suitable for Sonnet/Haiku to pick up. Each is self-contained and
can be tackled independently.

---

## Code Quality & Consistency

- [x] **Add file header comments to all .c/.h files.**
      Every source file should have a brief `@file` / `@brief` block
      explaining what the module does and how it fits into the system.
      Files that already have headers (control_pid.c, fall_detector.c,
      app_state_machine.c, main.c) can be used as templates.

- [ ] **Add teaching comments to `imu_lsm6dsox.c`.**
      Explain the register map, what ODR means, how the raw-to-g
      conversion works (0.061 mg/LSB), and why we read 6 bytes at once
      (burst read for atomic XYZ snapshot).

- [ ] **Add teaching comments to `motor_tpm8837.c`.**
      Explain the H-bridge direction control (IN1/IN2), what nSLEEP
      does, and why there's a 2% deadband.

- [ ] **Add teaching comments to `usb_cdc_console.c`.**
      Explain the command parser structure: tokenize -> dispatch ->
      validate -> respond.  Mention how the action enum lets the
      driver layer stay decoupled from the app layer.

- [x] **Wire `board_pins` mapping into drivers.**
      The `board_pins.c` struct defines canonical pin names but the
      motor driver uses hardcoded string literals ("M_IN1", etc.).
      Either pass the pin map into `motor_init()` / `imu_init()`, or
      remove the `board_pins` abstraction if it isn't adding value.

## Architecture Improvements

- [x] **Eliminate duplicated state in `app_context_t`.**
      Currently `console_runtime_t`, `system_status_t`, and
      `control_config_t` all store overlapping copies of the PID
      gains, loop_hz, and armed state.  The `app_apply_console_runtime()`
      function manually syncs them, which is fragile.
      Refactor so that:
      1. Console commands write directly to `control_config_t` (with
         validation).
      2. `system_status_t` is computed on-demand via a
         `app_build_status()` function rather than cached as a field.
      3. Remove `scheduler_loop_hz` (duplicate of `control_config.loop_hz`).

- [x] **Move `system_status_t` out of `usb_cdc_console.h`.**
      This is an app-level type that happens to live in a driver header.
      Move it to `app/app_status.h` or `common/types.h` and have the
      console include it from there.

- [ ] **Add transition validation to the state machine.**
      Currently any code can set `ctx->system_state.mode` directly
      (e.g., `task_control.c` sets RUNNING/IDLE).  Add a single
      `app_state_transition()` function that validates legal transitions
      and rejects illegal ones (e.g., FAULT -> RUNNING should be
      impossible).

- [ ] **Make the PID derivative term less noisy.**
      The current backward-difference derivative amplifies sensor noise.
      Add a first-order low-pass filter on the derivative:
      `d_filtered = alpha * d_raw + (1 - alpha) * d_prev`
      with alpha configurable via console (`set d_alpha 0.2`).

## Hardware Integration

- [ ] **Replace FSP shim stubs with real FSP API calls.**
      See `firmware/platform/fsp/README.md` for the step-by-step plan.
      Each function in `fsp_shim.c` needs a real implementation using
      the Renesas FSP HAL (R_GPT, R_IIC_MASTER, R_USB, etc.).

- [ ] **Wire timer ISR to `isr_timer_trigger_on_tick()`.**
      Configure a GPT timer at the control loop frequency.  In the
      ISR callback, call `isr_timer_trigger_on_tick(fsp_time_us())`.
      This replaces the polling check in `main.c`.

- [ ] **Create and start FreeRTOS tasks.**
      Create three tasks using the entry points in `rtos/`:
      - `task_control` (highest priority, timer-triggered)
      - `task_command` (medium priority, blocks on USB RX)
      - `task_telemetry` (lowest priority, periodic STATUS output)
      This replaces the bare-metal super-loop in `main.c`.

- [ ] **Add IMU data-ready interrupt support.**
      Use the IMU INT1 pin (P104) to trigger reads only when new data
      is available, instead of polling.  This saves power and
      guarantees we never read stale data.

## Testing

- [ ] **Update Python reference models to match refactored C code.**
      After any algorithm changes (e.g., derivative filter, new console
      commands), update `tests/reference/control_models.py` and
      `tests/reference/command_parser.py` to match.

- [ ] **Add unit tests for new console commands.**
      Test `log`, `dump`, `reset_stats`, and `version` in
      `tests/unit/test_command_parser.py`.

- [ ] **Add unit tests for `debug_log` module.**
      Test enable/disable, category name lookup, and output formatting.

- [ ] **Add unit tests for `math_utils.h` `clampf()`.**
      Test edge cases: lo > hi, NaN input, identical lo/hi.

## Features

- [ ] **Add configurable fall detector thresholds via console.**
      `set fall_angle 45` / `set recover_angle 15` / etc.
      Currently these are only set at init from `APP_CONFIG` constants.

- [ ] **Add a `save` / `load` command to persist tuning.**
      Write PID gains and loop_hz to flash/EEPROM so they survive
      power cycles.  Students shouldn't have to re-enter gains every
      time they reset the board.

- [ ] **Add a `scope` command for high-rate data streaming.**
      `scope on 100` -- stream angle + PWM at 100 Hz in CSV format
      for easy plotting in a serial plotter or Python script.

- [ ] **Add gyroscope fusion for better angle estimation.**
      The current angle uses only accelerometer data (atan2), which
      is noisy during motion.  A complementary filter blending accel
      + gyro data gives a much smoother, more responsive angle:
      `angle = alpha * (angle + gyro * dt) + (1 - alpha) * accel_angle`

- [ ] **Add a watchdog timer.**
      If the main loop or control task hangs, the watchdog resets the
      MCU.  Essential for safety when the motor is running.

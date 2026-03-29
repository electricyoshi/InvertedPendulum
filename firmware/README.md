# Firmware Workspace

This folder contains the FreeRTOS-oriented firmware architecture for the inverted pendulum board.

## Current status

- Architecture and module boundaries are in place.
- Hardware-facing APIs are abstracted through `platform/fsp/fsp_shim.*`.
- USB command shell contract, control law, scheduler stats, and safety/fall logic are implemented.
- Integration with generated FSP/e2 studio project files is intentionally separated into `platform/fsp/`.

## Next integration step

1. Generate the RA4M1 + FreeRTOS baseline project in e2 studio/FSP.
2. Copy/link generated files into `firmware/platform/fsp/`.
3. Replace shim function bodies in `fsp_shim.c` with FSP API calls.
4. Enable task creation/startup in your FSP startup path.

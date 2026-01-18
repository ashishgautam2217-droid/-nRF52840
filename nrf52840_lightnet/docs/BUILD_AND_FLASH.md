# Build & Flash (nRF52840 DK)

This project is designed to be built **with the Nordic nRF5 SDK** and the **GNU Arm Embedded Toolchain**.

## 1) Install prerequisites

### GNU Arm Embedded Toolchain
- Install Arm GNU toolchain that provides `arm-none-eabi-g++`.

### Nordic command line tools
- Install `nrfjprog` (part of Nordic nRF Command Line Tools).

### Nordic nRF5 SDK
- Download and extract the nRF5 SDK (17.x recommended).
- Note its path (example):
  - `~/nRF5_SDK_17.1.0`

## 2) Place code in/near SDK

Option A (recommended):
- Copy this repository into the SDK examples tree:
  - `nRF5_SDK_17.1.0/examples/peripheral/lightnet_demo/`

Option B:
- Keep it elsewhere, but ensure the Makefile variable `SDK_ROOT` points to your SDK.

## 3) Configure addresses / roles

You typically program **two** boards:
- Board A: self=0x0001 (PINGER), peer=0x0002
- Board B: self=0x0002 (RESPONDER)

You can set these via `CFLAGS` in the Makefile or by editing `main.cpp` macros.

Example overrides (in Makefile):
- Add:
  - `CFLAGS += -DLIGHTNET_SELF_ADDR=0x0001 -DLIGHTNET_PEER_ADDR=0x0002 -DLIGHTNET_ROLE_PINGER=1`

For the responder:
- `CFLAGS += -DLIGHTNET_SELF_ADDR=0x0002 -DLIGHTNET_PEER_ADDR=0x0001 -DLIGHTNET_ROLE_PINGER=0`

## 4) Build

From `examples/lightnet_demo/`:

```bash
make SDK_ROOT=~/nRF5_SDK_17.1.0 GNU_INSTALL_ROOT=/path/to/arm-gnu-toolchain/bin/..
```

Artifacts:
- `_build/lightnet_demo.elf`
- `_build/lightnet_demo.hex`
- `_build/lightnet_demo.bin`

## 5) Flash (J-Link)

Connect the nRF52840 DK via USB.

```bash
make flash SDK_ROOT=~/nRF5_SDK_17.1.0
```

Or manually:

```bash
nrfjprog --program _build/lightnet_demo.hex --sectorerase --verify --reset
```

## 6) View logs

- Use **J-Link RTT Viewer** (SEGGER) to view `NRF_LOG` output (recommended).
- Or replace backend with UART by enabling UART backend in `sdk_config.h` and adding SDK UART drivers.

## Notes
- This is a minimal stack intended as a starting point.
- For production, consider:
  - scheduling (timeslots) if SoftDevice/BLE is used
  - robust timers instead of `nrf_delay_*`
  - encryption/authentication
  - fragmentation/reassembly for large payloads

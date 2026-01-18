# nRF52840 LightNet (Lightweight MAC + Network Layer)

This package provides a small proprietary 2.4 GHz MAC + simple network layer for **nRF52840** using the **nRF5 SDK** (no SoftDevice required).

## Features
- C++ MAC + network layer (single-hop) on top of NRF_RADIO
- Reliable **unicast** with optional ACK + retry
- **Broadcast** messaging
- **Channel scanning** (RSSI sampling) and best-channel selection
- Basic **collision avoidance** (CSMA/CA-style: RSSI check + random backoff)
- Upper-layer APIs: init, scan, set channel, send, callbacks

## Assumptions
- Uses nRF52840 DK (PCA10056)
- Uses GNU Arm Embedded Toolchain (`arm-none-eabi-g++`)
- Uses Segger J-Link for flashing (via `nrfjprog` or J-Link tools)
- Requires the Nordic **nRF5 SDK** installed locally (tested layout: SDK 17.x)

> Note: This repository contains only the application + stack code. It does **not** include Nordic SDK sources.

## Directory layout
- `stack/` : PHY/MAC/Network implementation (C++)
- `include/` : public headers for apps
- `examples/lightnet_demo/` : example app showing messaging + measurement
- `docs/` : performance report template + build/flash notes
- `tools/` : host-side helper scripts (optional)

## Quick start
See `docs/BUILD_AND_FLASH.md`.

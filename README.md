Title: LightNet Wireless Mesh Demo for nRF52840

Description: This project implements a low-latency wireless communication stack (LightNet) on the nRF52840 SoC using the nRF5 SDK v17.1.0. The demo features a "Pinger" role that transmits counter data and a "Responder" role for data logging.

Key Technical Achievements & Bug Fixes:

Resolved SDK Integration Issues: Successfully addressed multiple "fatal error: No such file or directory" issues by mapping complex nested SDK paths, including the CMSIS core headers (core_cm4.h), memory management libraries (nrf_memobj.h), and sorting utilities (nrf_sortlist.h).

Hardware Abstraction Layer (HAL) Configuration: Fixed critical macro expansion errors in app_timer.c related to SWI_IRQn by correctly defining APP_TIMER_CONFIG_SWI_NUMBER in the sdk_config.h.

Build System Optimization: Developed a robust Makefile and CMake configuration to handle C++17 features on bare-metal ARM Cortex-M4 hardware while managing link-time dependencies for Segger RTT logging and SDK drivers.

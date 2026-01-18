#include <cstdint>
#include <cstddef>
#include <cstdio>

#include "lightnet.hpp"

// Nordic SDK
#include "nrf_delay.h"
#include "nrf.h"
#include "app_error.h"
#include "boards.h"
#include "app_timer.h"

// Logging: default to SEGGER RTT if enabled in sdk_config.
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"

using namespace lightnet;

// Demo configuration
#ifndef LIGHTNET_SELF_ADDR
#define LIGHTNET_SELF_ADDR 0x0001
#endif

#ifndef LIGHTNET_PEER_ADDR
#define LIGHTNET_PEER_ADDR 0x0002
#endif

#ifndef LIGHTNET_ROLE_PINGER
#define LIGHTNET_ROLE_PINGER 1
#endif

static void rx_cb(addr16_t src, addr16_t dst, const uint8_t* payload, size_t len, int8_t rssi_dbm) {
  // Keep ISR callback short; defer heavy work if needed.
  NRF_LOG_INFO("RX from 0x%04x to 0x%04x len=%d rssi=%d", src, dst, (int)len, (int)rssi_dbm);
  if (len > 0) {
    // Print first few bytes.
    char tmp[64];
    size_t n = (len < 16) ? len : 16;
    for (size_t i = 0; i < n; i++) {
      std::snprintf(&tmp[i*3], sizeof(tmp) - (i*3), "%02X ", payload[i]);
    }
    NRF_LOG_INFO("DATA: %s", n ? tmp : "");
  }
}

static void log_init() {
  APP_ERROR_CHECK(NRF_LOG_INIT(nullptr));
  NRF_LOG_DEFAULT_BACKENDS_INIT();
}

static void timers_init() {
  APP_ERROR_CHECK(app_timer_init());
}

int main(void) {
  bsp_board_init(BSP_INIT_LEDS);
  log_init();
  timers_init();

  NRF_LOG_INFO("LightNet demo start");

  Config cfg{};
  cfg.self_addr = LIGHTNET_SELF_ADDR;
  cfg.channel = 40;
  cfg.tx_power_dbm = 0;
  cfg.max_retries = 5;
  cfg.ack_timeout_us = 4000;
  cfg.cca_rssi_threshold_dbm = -82;

  auto& net = LightNet::instance();
  net.init(cfg);
  net.set_rx_callback(&rx_cb);

  // Optional: scan and select best channel at boot.
  const uint8_t best = net.scan_best_channel(20, 80, 4);
  NRF_LOG_INFO("Selected channel %d", best);

  net.start();

#if LIGHTNET_ROLE_PINGER
  NRF_LOG_INFO("Role: PINGER (self=0x%04x peer=0x%04x)", cfg.self_addr, (addr16_t)LIGHTNET_PEER_ADDR);
  uint32_t counter = 0;

  while (true) {
    uint8_t msg[16];
    // payload: [counter(4)][pattern]
    msg[0] = (uint8_t)(counter);
    msg[1] = (uint8_t)(counter >> 8);
    msg[2] = (uint8_t)(counter >> 16);
    msg[3] = (uint8_t)(counter >> 24);
    for (int i = 4; i < 16; i++) msg[i] = 0xA0 + (uint8_t)i;

    TxResult r = net.send((addr16_t)LIGHTNET_PEER_ADDR, msg, sizeof(msg), true);
    NRF_LOG_INFO("TX #%d => %d", (int)counter, (int)r);

    // LED0 toggles on successful TX
    if (r == TxResult::Ok) {
      bsp_board_led_invert(BSP_BOARD_LED_0);
    } else {
      bsp_board_led_invert(BSP_BOARD_LED_1);
    }

    counter++;

    NRF_LOG_FLUSH();
    nrf_delay_ms(500);
  }
#else
  NRF_LOG_INFO("Role: RESPONDER (self=0x%04x)", cfg.self_addr);
  while (true) {
    // Responder just keeps RX on and logs.
    NRF_LOG_FLUSH();
    __WFE();
  }
#endif
}

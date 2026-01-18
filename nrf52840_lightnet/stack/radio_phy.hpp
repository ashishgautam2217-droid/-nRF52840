#pragma once

#include <cstdint>
#include <cstddef>

namespace lightnet {

struct RadioConfig {
  uint8_t channel = 40;
  int8_t tx_power_dbm = 0;
  uint32_t bitrate = 1000000;
  uint32_t network_id = 0xC0DECAFE;
};

using RadioRxFn = void(*)(const uint8_t* data, size_t len, int8_t rssi_dbm);

class RadioPhy {
 public:
  static RadioPhy& instance();

  void init(const RadioConfig& cfg);
  void set_channel(uint8_t ch);
  void set_tx_power(int8_t dbm);

  // Start continuous RX; incoming packets trigger callback.
  void start_rx(RadioRxFn cb);
  void stop();

  // Blocking TX (returns true if transmitted). RX is restored after TX.
  bool tx_blocking(const uint8_t* data, size_t len);

  // Sample RSSI (blocking). Returns RSSI in dBm (approx).
  int8_t rssi_sample(uint16_t settle_us);

 private:
  RadioPhy() = default;
  RadioConfig cfg_{};
  RadioRxFn rx_cb_ = nullptr;

  // internal buffer needs to be in RAM, aligned.
  alignas(4) uint8_t rx_buf_[256];
  alignas(4) uint8_t tx_buf_[256];

  void configure_radio_();
  void enter_rx_();
  void irq_handler_();

  friend void RADIO_IRQHandler(void);
};

} // namespace lightnet

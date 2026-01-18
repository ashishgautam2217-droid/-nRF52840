#pragma once

#include <cstdint>
#include <cstddef>

namespace lightnet {

// 16-bit short address, similar to 802.15.4 short addresses.
using addr16_t = uint16_t;
static constexpr addr16_t BROADCAST_ADDR = 0xFFFF;

enum class TxResult : uint8_t {
  Ok = 0,
  Busy,
  NoAck,
  CcaFail,
  Invalid,
  Error,
};

struct RadioStats {
  uint32_t tx_ok = 0;
  uint32_t tx_fail = 0;
  uint32_t rx_ok = 0;
  uint32_t rx_crc_fail = 0;
  uint32_t ack_tx = 0;
  uint32_t ack_rx = 0;
  uint32_t cca_busy = 0;
  uint32_t retries = 0;
};

struct Config {
  addr16_t self_addr = 0x0001;
  uint8_t channel = 40;          // Proprietary channel index (maps to 2400+channel MHz)
  uint8_t tx_power_dbm = 0;      // -40..+8 depending on device
  uint32_t bitrate = 1000000;    // 1Mbps default
  uint8_t max_retries = 3;
  uint16_t ack_timeout_us = 3000;
  uint16_t cca_rssi_threshold_dbm = -80; // considered busy if RSSI > threshold
  uint16_t cca_check_us = 128;   // how long to wait/sense for RSSI sampling
  uint16_t backoff_min_us = 300;
  uint16_t backoff_max_us = 2000;
  uint32_t network_id = 0xC0DECAFE; // used in address/whitening seed (simple network separation)
};

// Receive callback: called from radio IRQ context. Keep it short.
using RxCallback = void(*)(addr16_t src, addr16_t dst, const uint8_t* payload, size_t len, int8_t rssi_dbm);

class LightNet {
 public:
  static LightNet& instance();

  // Initialize stack; config can be changed later (except self_addr recommended static).
  void init(const Config& cfg);

  // Start receiver loop (puts radio in RX).
  void start();

  // Stop radio.
  void stop();

  // Set callback for received DATA frames.
  void set_rx_callback(RxCallback cb);

  // Set channel immediately.
  void set_channel(uint8_t ch);

  // Scan channels in [ch_first, ch_last] and return best channel (lowest average RSSI).
  // This is a blocking call (intended to run at boot), takes ~ (N * samples * cca_check_us).
  uint8_t scan_best_channel(uint8_t ch_first, uint8_t ch_last, uint8_t samples_per_channel);

  // Send unicast/broadcast.
  // - If dst==BROADCAST_ADDR, no ACK is used.
  // - If request_ack=true, MAC requests ACK for unicast.
  TxResult send(addr16_t dst, const uint8_t* payload, size_t len, bool request_ack);

  const RadioStats& stats() const;
  Config config() const;

 private:
  LightNet();
  Config cfg_{};
  RxCallback rx_cb_ = nullptr;
  RadioStats stats_{};

  // Non-copyable
  LightNet(const LightNet&) = delete;
  LightNet& operator=(const LightNet&) = delete;
};

} // namespace lightnet

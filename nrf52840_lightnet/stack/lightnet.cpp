#include "../include/lightnet.hpp"
#include "frame.hpp"
#include "radio_phy.hpp"
#include "rng.hpp"

#include "nrf_delay.h"
#include "nrf.h"

namespace lightnet {

static LightNet* g_net = nullptr;
static Rng g_rng;

static inline uint32_t systick_now() {
  return SysTick->VAL;
}

static inline uint32_t mix_seed(uint32_t a, uint32_t b, uint32_t c) {
  // quick mix
  uint32_t x = a ^ (b + 0x9E3779B9u) ^ (c << 6) ^ (c >> 2);
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  return x;
}

// Radio RX callback: parse frames and handle ACK/data.
static void on_radio_rx(const uint8_t* data, size_t len, int8_t rssi_dbm);

LightNet& LightNet::instance() {
  static LightNet inst;
  return inst;
}

LightNet::LightNet() {
  g_net = this;
}

void LightNet::init(const Config& cfg) {
  cfg_ = cfg;

  // seed RNG
  const uint32_t seed = mix_seed(cfg_.network_id, cfg_.self_addr, systick_now());
  g_rng.seed(seed);

  RadioConfig rc{};
  rc.channel = cfg_.channel;
  rc.tx_power_dbm = static_cast<int8_t>(cfg_.tx_power_dbm);
  rc.bitrate = cfg_.bitrate;
  rc.network_id = cfg_.network_id;
  RadioPhy::instance().init(rc);
}

void LightNet::start() {
  RadioPhy::instance().start_rx(&on_radio_rx);
}

void LightNet::stop() {
  RadioPhy::instance().stop();
}

void LightNet::set_rx_callback(RxCallback cb) {
  rx_cb_ = cb;
}

void LightNet::set_channel(uint8_t ch) {
  cfg_.channel = ch;
  RadioPhy::instance().set_channel(ch);
}

uint8_t LightNet::scan_best_channel(uint8_t ch_first, uint8_t ch_last, uint8_t samples_per_channel) {
  if (ch_last < ch_first) return cfg_.channel;

  uint8_t best_ch = cfg_.channel;
  int32_t best_score = 127; // higher is worse (less negative RSSI is more busy)

  for (uint8_t ch = ch_first; ch <= ch_last; ch++) {
    RadioPhy::instance().set_channel(ch);

    int32_t sum = 0;
    for (uint8_t s = 0; s < samples_per_channel; s++) {
      const int8_t rssi = RadioPhy::instance().rssi_sample(cfg_.cca_check_us);
      sum += static_cast<int32_t>(rssi);
    }

    const int32_t avg = sum / samples_per_channel;
    // We want the lowest activity: more negative RSSI is better.
    // So choose the channel with the smallest avg RSSI (e.g., -95 better than -70).
    if (avg < best_score) {
      best_score = avg;
      best_ch = ch;
    }
  }

  set_channel(best_ch);
  return best_ch;
}

static bool cca_is_clear(const Config& cfg, RadioStats& stats) {
  const int8_t rssi = RadioPhy::instance().rssi_sample(cfg.cca_check_us);
  // busy if rssi > threshold (e.g., -70 is busier than -85)
  const bool clear = (rssi <= static_cast<int8_t>(cfg.cca_rssi_threshold_dbm));
  if (!clear) stats.cca_busy++;
  return clear;
}

// A very small ACK wait mechanism.
static volatile bool g_waiting_ack = false;
static volatile uint8_t g_expected_ack_seq = 0;
static volatile bool g_got_ack = false;

TxResult LightNet::send(addr16_t dst, const uint8_t* payload, size_t len, bool request_ack) {
  if (!payload && len != 0) return TxResult::Invalid;
  if (len > MAX_PAYLOAD) return TxResult::Invalid;

  // Broadcast never uses ACK.
  if (dst == BROADCAST_ADDR) request_ack = false;

  // Build frame into local buffer.
  uint8_t frame_buf[MAX_FRAME + 1] = {0};
  FrameHeader hdr{};
  hdr.type = static_cast<uint8_t>(FrameType::Data);
  hdr.flags = request_ack ? FLAG_ACK_REQUEST : 0;
  static uint8_t seq = 0;
  hdr.seq = ++seq;
  hdr.src = cfg_.self_addr;
  hdr.dst = dst;
  hdr.len = static_cast<uint8_t>(len);

  // Over-the-air packet uses NRF_RADIO length prefix.
  // radio packet: [LEN][FRAME...]
  const size_t wire_len = sizeof(FrameHeader) + len;
  frame_buf[0] = static_cast<uint8_t>(wire_len);
  // copy header
  for (size_t i = 0; i < sizeof(FrameHeader); i++) {
    frame_buf[1 + i] = reinterpret_cast<uint8_t*>(&hdr)[i];
  }
  for (size_t i = 0; i < len; i++) {
    frame_buf[1 + sizeof(FrameHeader) + i] = payload[i];
  }

  // CSMA/CA: sense + backoff
  const uint8_t max_tries = cfg_.max_retries + 1;

  for (uint8_t attempt = 0; attempt < max_tries; attempt++) {
    if (!cca_is_clear(cfg_, stats_)) {
      const uint32_t bo = g_rng.range(cfg_.backoff_min_us, cfg_.backoff_max_us);
      nrf_delay_us(bo);
      continue;
    }

    // Prepare ACK state.
    if (request_ack) {
      g_waiting_ack = true;
      g_expected_ack_seq = hdr.seq;
      g_got_ack = false;
    }

    const bool ok = RadioPhy::instance().tx_blocking(frame_buf, 1 + wire_len);
    if (!ok) {
      stats_.tx_fail++;
      return TxResult::Error;
    }

    if (!request_ack) {
      stats_.tx_ok++;
      return TxResult::Ok;
    }

    // Wait for ACK.
    const uint32_t loops = cfg_.ack_timeout_us / 10;
    for (uint32_t i = 0; i < loops; i++) {
      if (g_got_ack) break;
      nrf_delay_us(10);
    }

    g_waiting_ack = false;

    if (g_got_ack) {
      stats_.tx_ok++;
      return TxResult::Ok;
    }

    stats_.retries++;
  }

  stats_.tx_fail++;
  return TxResult::NoAck;
}

const RadioStats& LightNet::stats() const {
  return stats_;
}

Config LightNet::config() const {
  return cfg_;
}

static void send_ack(addr16_t dst, uint8_t seq) {
  if (!g_net) return;

  uint8_t buf[1 + sizeof(FrameHeader)] = {0};
  FrameHeader hdr{};
  hdr.type = static_cast<uint8_t>(FrameType::Ack);
  hdr.flags = 0;
  hdr.seq = seq;
  hdr.src = g_net->cfg_.self_addr;
  hdr.dst = dst;
  hdr.len = 0;

  const size_t wire_len = sizeof(FrameHeader);
  buf[0] = static_cast<uint8_t>(wire_len);
  for (size_t i = 0; i < sizeof(FrameHeader); i++) {
    buf[1 + i] = reinterpret_cast<uint8_t*>(&hdr)[i];
  }

  (void)RadioPhy::instance().tx_blocking(buf, 1 + wire_len);
  g_net->stats_.ack_tx++;
}

static void on_radio_rx(const uint8_t* data, size_t len, int8_t rssi_dbm) {
  if (!g_net || !data || len < sizeof(FrameHeader)) return;

  const FrameHeader* hdr = reinterpret_cast<const FrameHeader*>(data);
  const FrameType t = static_cast<FrameType>(hdr->type);

  if (t == FrameType::Ack) {
    // ACK handling
    if (g_waiting_ack && hdr->seq == g_expected_ack_seq && hdr->dst == g_net->cfg_.self_addr) {
      g_got_ack = true;
      g_net->stats_.ack_rx++;
    }
    return;
  }

  if (t != FrameType::Data) return;

  const addr16_t dst = hdr->dst;
  const addr16_t src = hdr->src;

  // Filter: accept unicast to us or broadcast.
  if (!(dst == g_net->cfg_.self_addr || dst == BROADCAST_ADDR)) {
    return;
  }

  // Validate payload length.
  const size_t pay_len = hdr->len;
  if (sizeof(FrameHeader) + pay_len != len) {
    return;
  }

  g_net->stats_.rx_ok++;

  // Send ACK if requested and unicast.
  if ((hdr->flags & FLAG_ACK_REQUEST) && dst == g_net->cfg_.self_addr) {
    send_ack(src, hdr->seq);
  }

  if (g_net->rx_cb_) {
    const uint8_t* payload = data + sizeof(FrameHeader);
    g_net->rx_cb_(src, dst, payload, pay_len, rssi_dbm);
  }
}

} // namespace lightnet

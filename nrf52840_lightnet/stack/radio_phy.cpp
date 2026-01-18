#include "radio_phy.hpp"

// Nordic headers are expected from nRF5 SDK.
#include "nrf.h"
#include "nrf_delay.h"

namespace lightnet {

static RadioPhy* g_radio = nullptr;

RadioPhy& RadioPhy::instance() {
  static RadioPhy inst;
  return inst;
}

static uint32_t freq_from_channel(uint8_t ch) {
  // Proprietary mapping: frequency (MHz) = 2400 + ch
  // Valid range for RADIO->FREQUENCY is 0..100 (2400..2500 MHz)
  return static_cast<uint32_t>(ch);
}

void RadioPhy::init(const RadioConfig& cfg) {
  g_radio = this;
  cfg_ = cfg;
  configure_radio_();

  // Enable RADIO IRQ
  NVIC_ClearPendingIRQ(RADIO_IRQn);
  NVIC_SetPriority(RADIO_IRQn, 1);
  NVIC_EnableIRQ(RADIO_IRQn);
}

void RadioPhy::set_channel(uint8_t ch) {
  cfg_.channel = ch;
  NRF_RADIO->FREQUENCY = freq_from_channel(ch);
}

void RadioPhy::set_tx_power(int8_t dbm) {
  cfg_.tx_power_dbm = dbm;
  // Map common values (nRF52 supports -40,-20,-16,-12,-8,-4,0,2,3,4,5,6,7,8)
  // Fallback to 0 if unknown.
  switch (dbm) {
    case -40: NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg40dBm; break;
    case -20: NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg20dBm; break;
    case -16: NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg16dBm; break;
    case -12: NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg12dBm; break;
    case -8:  NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg8dBm; break;
    case -4:  NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Neg4dBm; break;
    case 0:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_0dBm; break;
    case 2:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos2dBm; break;
    case 3:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos3dBm; break;
    case 4:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos4dBm; break;
    case 5:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos5dBm; break;
    case 6:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos6dBm; break;
    case 7:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos7dBm; break;
    case 8:   NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_Pos8dBm; break;
    default:  NRF_RADIO->TXPOWER = RADIO_TXPOWER_TXPOWER_0dBm; break;
  }
}

void RadioPhy::configure_radio_() {
  NRF_RADIO->POWER = 1;

  // Choose bitrate
  if (cfg_.bitrate == 2000000) {
    NRF_RADIO->MODE = RADIO_MODE_MODE_Nrf_2Mbit;
  } else {
    NRF_RADIO->MODE = RADIO_MODE_MODE_Nrf_1Mbit;
  }

  // Packet configuration: 1-byte length, 0-bit S0, 0-bit S1
  NRF_RADIO->PCNF0 = (0 << RADIO_PCNF0_S0LEN_Pos) |
                    (8 << RADIO_PCNF0_LFLEN_Pos) |
                    (0 << RADIO_PCNF0_S1LEN_Pos);

  // Max payload length: 255 (we'll keep <= 250)
  NRF_RADIO->PCNF1 = (RADIO_PCNF1_WHITEEN_Enabled << RADIO_PCNF1_WHITEEN_Pos) |
                    (RADIO_PCNF1_ENDIAN_Little << RADIO_PCNF1_ENDIAN_Pos) |
                    (3 << RADIO_PCNF1_BALEN_Pos) |  // base address length in bytes
                    (255 << RADIO_PCNF1_MAXLEN_Pos) |
                    (0 << RADIO_PCNF1_STATLEN_Pos);

  // Simple "network id" into base/prefix/CRC init for separation
  const uint32_t base0 = 0x89BED600u ^ cfg_.network_id;
  NRF_RADIO->BASE0 = base0;
  NRF_RADIO->PREFIX0 = 0xC3u; // fixed prefix

  NRF_RADIO->TXADDRESS = 0x00;
  NRF_RADIO->RXADDRESSES = 0x01; // enable pipe 0

  // CRC
  NRF_RADIO->CRCCNF = RADIO_CRCCNF_LEN_Two;
  NRF_RADIO->CRCINIT = 0xFFFFu ^ cfg_.network_id;
  NRF_RADIO->CRCPOLY = 0x11021u;

  set_channel(cfg_.channel);
  set_tx_power(static_cast<int8_t>(cfg_.tx_power_dbm));

  // Shortcuts: Ready->Start; End->Disable
  NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_END_DISABLE_Msk;

  // Use RX/TX buffers
  NRF_RADIO->PACKETPTR = reinterpret_cast<uint32_t>(rx_buf_);

  // Enable interrupts
  NRF_RADIO->INTENCLR = 0xFFFFFFFF;
  NRF_RADIO->INTENSET = RADIO_INTENSET_END_Msk | RADIO_INTENSET_CRCOK_Msk | RADIO_INTENSET_CRCERROR_Msk;
}

void RadioPhy::start_rx(RadioRxFn cb) {
  rx_cb_ = cb;
  enter_rx_();
}

void RadioPhy::enter_rx_() {
  NRF_RADIO->PACKETPTR = reinterpret_cast<uint32_t>(rx_buf_);
  NRF_RADIO->EVENTS_DISABLED = 0;
  NRF_RADIO->TASKS_RXEN = 1;
}

void RadioPhy::stop() {
  NRF_RADIO->TASKS_DISABLE = 1;
  while (NRF_RADIO->STATE != RADIO_STATE_STATE_Disabled) {
    // spin
  }
}

bool RadioPhy::tx_blocking(const uint8_t* data, size_t len) {
  if (len == 0 || len > sizeof(tx_buf_)) return false;

  // Stop RX, then TX, then restore RX.
  stop();

  for (size_t i = 0; i < len; i++) tx_buf_[i] = data[i];
  NRF_RADIO->PACKETPTR = reinterpret_cast<uint32_t>(tx_buf_);

  NRF_RADIO->EVENTS_END = 0;
  NRF_RADIO->TASKS_TXEN = 1;

  // Wait until END
  while (NRF_RADIO->EVENTS_END == 0) {
    // spin
  }

  // Restore RX
  enter_rx_();
  return true;
}

int8_t RadioPhy::rssi_sample(uint16_t settle_us) {
  // Ensure RX enabled to measure RSSI.
  // Enter RX state if not already.
  if (NRF_RADIO->STATE == RADIO_STATE_STATE_Disabled) {
    enter_rx_();
  }

  // Wait a bit for RX to settle
  nrf_delay_us(settle_us);

  NRF_RADIO->TASKS_RSSISTART = 1;
  // RSSISAMPLE is updated when RSSIEND event occurs, but simplest is short delay.
  nrf_delay_us(40);
  NRF_RADIO->TASKS_RSSISTOP = 1;

  // RSSISAMPLE is a positive value representing -RSSI(dBm)
  const int8_t rssi_dbm = -static_cast<int8_t>(NRF_RADIO->RSSISAMPLE);
  return rssi_dbm;
}

void RadioPhy::irq_handler_() {
  // CRCOK indicates a valid packet; use END as well.
  if (NRF_RADIO->EVENTS_CRCOK) {
    NRF_RADIO->EVENTS_CRCOK = 0;

    // Packet length is first byte (LFLEN=8). RX buffer layout is [len][payload...]
    const uint8_t pkt_len = rx_buf_[0];
    if (pkt_len > 0 && pkt_len < sizeof(rx_buf_)-1) {
      if (rx_cb_) {
        // RSSI sample approximated by RSSISAMPLE at the time; take now.
        const int8_t rssi_dbm = -static_cast<int8_t>(NRF_RADIO->RSSISAMPLE);
        rx_cb_(&rx_buf_[1], pkt_len, rssi_dbm);
      }
    }
  }

  if (NRF_RADIO->EVENTS_CRCERROR) {
    NRF_RADIO->EVENTS_CRCERROR = 0;
  }

  if (NRF_RADIO->EVENTS_END) {
    NRF_RADIO->EVENTS_END = 0;
    // RX restarts automatically due to shortcuts (END->DISABLE + READY->START)
    // But we also keep RX enabled via TASKS_RXEN at DISABLED if needed.
    if (NRF_RADIO->STATE == RADIO_STATE_STATE_Disabled) {
      NRF_RADIO->TASKS_RXEN = 1;
    }
  }
}

} // namespace lightnet

extern "C" void RADIO_IRQHandler(void) {
  if (lightnet::g_radio) {
    lightnet::g_radio->irq_handler_();
  }
}

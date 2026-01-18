#pragma once

#include <cstdint>
#include <cstddef>

namespace lightnet {

// Simple frame types.
enum class FrameType : uint8_t {
  Data = 0x01,
  Ack  = 0x02,
};

// Wire header (little-endian fields)
// [type][flags][seq][src_lo][src_hi][dst_lo][dst_hi][len][payload...]
// flags: bit0 = ACK_REQUEST
struct __attribute__((packed)) FrameHeader {
  uint8_t type;
  uint8_t flags;
  uint8_t seq;
  uint16_t src;
  uint16_t dst;
  uint8_t len;
};

static constexpr uint8_t FLAG_ACK_REQUEST = 1u << 0;

static constexpr size_t MAX_PAYLOAD = 200; // keep small, radio packet length limit applies
static constexpr size_t MAX_FRAME   = sizeof(FrameHeader) + MAX_PAYLOAD;

} // namespace lightnet

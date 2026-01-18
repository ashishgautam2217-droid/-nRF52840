#pragma once
#include <cstdint>

namespace lightnet {

// Lightweight RNG used for backoff. Uses ARM SysTick + a xorshift.
class Rng {
 public:
  void seed(uint32_t s);
  uint32_t next_u32();
  uint32_t range(uint32_t min_incl, uint32_t max_incl);
 private:
  uint32_t state_ = 0x12345678;
};

} // namespace lightnet

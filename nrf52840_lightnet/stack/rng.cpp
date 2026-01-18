#include "rng.hpp"

namespace lightnet {

void Rng::seed(uint32_t s) {
  if (s == 0) s = 0xA5A5A5A5;
  state_ = s;
}

uint32_t Rng::next_u32() {
  // xorshift32
  uint32_t x = state_;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  state_ = x;
  return x;
}

uint32_t Rng::range(uint32_t min_incl, uint32_t max_incl) {
  if (max_incl <= min_incl) return min_incl;
  const uint32_t span = (max_incl - min_incl) + 1;
  return min_incl + (next_u32() % span);
}

} // namespace lightnet

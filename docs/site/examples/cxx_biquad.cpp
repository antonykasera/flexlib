#include <cstdio>

#include "flexlib/dsp.hpp"

int main() {
  static flexlib::dsp::Biquad<fm_q31, 2> lp;
  if (lp.butter(FD_LOWPASS, 0.01f) != FD_OK) {
    return 1;
  }

  static std::array<fm_q31, 1000> x, y;
  x.fill(INT32_C(1) << 30); /* a step to 0.5 */
  lp.process(x, y);
  std::printf("after 1000 samples: %ld\n", static_cast<long>(y.back()));

  fd_biquad_reset_q31(&lp.c()); /* the C API on the same object */
  std::printf("after a reset:      %ld\n",
              static_cast<long>(lp.step(INT32_C(1) << 30)));
  return 0;
}

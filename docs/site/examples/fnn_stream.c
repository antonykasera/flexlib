#include <stdio.h>

#include "fnn_quant.h"
#include "fnn_stream.h"

int main(void) {
  /* sum of the last 3 values */
  int8_t w[3] = {1, 1, 1}, hist[6], y;
  int32_t mult;
  int8_t rsh;
  fnn_quant_from_scale(1.0, &mult, &rsh);
  const FNN_Conv l = {.w = w,
                      .in = {1, 8, 1},
                      .out = {1, 6, 1},
                      .kh = 1,
                      .kw = 3,
                      .sh = 1,
                      .sw = 1,
                      .q = {&mult, &rsh, 1},
                      .o = {0, -128, 127}};
  FNN_Stream s;
  if (fnn_stream_init(&s, hist, 6, 3, 1, 1) != FNN_OK ||
      fnn_stream_conv1d_check(&l, &s) != FNN_OK) {
    return 1;
  }
  for (int t = 1; t <= 8; t++) {
    int8_t x = (int8_t)(t * t);
    if (fnn_stream_conv1d_s8(&l, &s, &x, &y)) {
      printf("after %d: %d\n", t, y);
    }
  }
  return 0;
}

#include <stdio.h>

#include "mlp.h"

int main(void) {
  static uint32_t arena[(MLP_ARENA_SIZE + 3U) / 4U]; /* 4-byte aligned */
  int8_t in[MLP_IN_LEN], out[MLP_OUT_LEN];
  /* four rows of a ramp from -60 to 60 */
  for (unsigned i = 0U; i < MLP_IN_LEN; i++) {
    in[i] = (int8_t)((int)(i % 16U) * 8 - 60);
  }
  mlp_run(in, out, (uint8_t *)arena);
  for (unsigned i = 0U; i < MLP_OUT_LEN; i++) {
    float p = (float)(out[i] - MLP_OUT_ZERO_POINT) * MLP_OUT_SCALE;
    printf("class %u: %.4f\n", i, (double)p);
  }
  return 0;
}

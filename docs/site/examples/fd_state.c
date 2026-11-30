#include <stdio.h>

#include "fd_fir.h"

#define TAPS 5U
#define CHUNK 16U

/* moving average of 5: 6554 is 0.2 in q15 */
static const fm_q15 h[TAPS] = {6554, 6554, 6554, 6554, 6554};

static fm_q15 state_l[FD_FIR_STATE_LEN(TAPS, CHUNK)];
static fm_q15 state_r[FD_FIR_STATE_LEN(TAPS, CHUNK)];

int main(void) {
  FD_FirQ15 left, right;
  fd_fir_init_q15(&left, h, TAPS, state_l, sizeof state_l / sizeof state_l[0]);
  fd_fir_init_q15(&right, h, TAPS, state_r, sizeof state_r / sizeof state_r[0]);

  fm_q15 xl[40], xr[40], yl[40], yr[40];
  for (int i = 0; i < 40; i++) {
    xl[i] = 1000;
    xr[i] = (fm_q15)(i % 2 ? -2000 : 2000);
  }
  fd_fir_q15(&left, xl, yl, 40U);
  fd_fir_q15(&right, xr, yr, 40U);

  printf("%d %d %d\n", yl[2], yl[39], yr[39]);
  return yl[39] == 1000 ? 0 : 1;
}

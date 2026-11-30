#include <math.h>
#include <stdio.h>

#include "fd_fft.h"
#include "fd_mfcc.h"
#include "fd_vec.h"
#include "fd_window.h"

#define N 512U
#define BANDS 40U
#define K 10U

int main(void) {
  /* 1 kHz at 16 kHz, half scale */
  static fm_q15 x[N] __attribute__((aligned(4))), w[N];
  for (uint32_t i = 0U; i < N; i++) {
    double a = 6.283185307179586 * 1000.0 * i / 16000.0;
    x[i] = (fm_q15)lrint(16384.0 * sin(a));
  }
  fd_window_q15(w, N, FD_WIN_HANN, true);
  fd_mul_q15(x, w, x, N);
  int32_t e = fd_rfft_q15(x, N);

  static uint16_t cnt[BANDS + 1U], wt[N / 2U + 1U];
  FD_Mel mel;
  static fm_q31 table[BANDS * K];
  FD_Dct dct;
  if (fd_mel_init(&mel, cnt, wt, N, 16000U, BANDS, 20U, 8000U) != FD_OK ||
      fd_dct2_init(&dct, table, BANDS, K) != FD_OK) {
    return 1;
  }

  uint64_t band[BANDS];
  int32_t r = fd_mel_q15(&mel, x, e, band);
  fm_q16 lg[BANDS];
  fd_log_q16(band, r, lg, BANDS);
  fm_q31 c[K];
  fd_dct2_q31(&dct, lg, c);

  uint32_t top = 0U;
  for (uint32_t b = 1U; b < BANDS; b++) {
    top = band[b] > band[top] ? b : top;
  }
  printf("band %u, c0 %.2f, c1 %.2f\n", top, (double)c[0] / 65536.0,
         (double)c[1] / 65536.0);
  return top > 0U && top < BANDS - 1U ? 0 : 1;
}

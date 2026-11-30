#include <stdio.h>

#include "fm_div.h"

int main(void) {
  /* ratio of two counts in Q15 */
  fm_q15 duty = fm_div_q15(1200, 4800);
  /* 10 V / 3 ohm in Q16.16 */
  fm_q16 amps = fm_div_q16(10 * FM_Q16_ONE, 3 * FM_Q16_ONE);
  /* division by 0 saturates */
  fm_q15 sat = fm_div_q15(-100, 0);
  printf("%d %ld %d\n", duty, (long)amps, sat);
  return duty == 8192 && amps == 218453 && sat == INT16_MIN ? 0 : 1;
}

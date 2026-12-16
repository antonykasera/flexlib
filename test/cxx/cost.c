/**
 * @file cost.c
 * @brief The calls cost.cpp makes, written in C on the C++ objects' layout
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cost.h"
#include "../../internal/fx_build.h"

static struct {
  FU_Ring r;
  uint8_t buf[64];
} ring;
static struct {
  FU_Queue q;
  uint32_t buf[16];
} queue;
static struct {
  FD_FirQ31 f;
  fm_q31 state[FD_FIR_STATE_LEN(32U, 32U)];
} fir;
static struct {
  FD_FirDecimQ15 d;
  fm_q15 state[FD_FIR_STATE_LEN(31U, 32U)];
} decim;
static struct {
  FD_BiquadQ31 f;
  fm_q31 c[10];
  fm_q31 state[FD_BIQUAD_STATE_LEN(2U)];
} bq;
static struct {
  FD_MovAvgQ31 m;
  fm_q31 buf[8];
} avg;
static struct {
  FD_LmsQ15 f;
  int32_t w[16];
  fm_q15 state[FD_LMS_STATE_LEN(16U, 32U)];
} lms;
static FD_Goertzel goertzel;
static FD_Nco nco;
static struct {
  FU_CobsRx rx;
  uint8_t buf[64];
} cobs;
static FM_PidQ16 pid_q16;
static FM_PidF32 pid_f32;
#if FX_FPU_PATH
#define RFFT_WORK NULL
#else
static fm_q31 rfft_work[256];
#define RFFT_WORK rfft_work
#endif

bool ring_put(uint8_t b) { return fu_ring_put(&ring.r, b); }
bool ring_get(uint8_t *b) { return fu_ring_get(&ring.r, b); }
size_t ring_write(const void *src, size_t n) {
  return fu_ring_write(&ring.r, src, n);
}
size_t ring_used(void) { return fu_ring_used(&ring.r); }
bool queue_push(const uint32_t *e) { return fu_queue_push(&queue.q, e); }
bool queue_pop(uint32_t *e) { return fu_queue_pop(&queue.q, e); }
void fir_init(void) {
  fd_fir_init_q31(&fir.f, cost_h, 32U, fir.state, FD_FIR_STATE_LEN(32U, 32U));
}
void fir_run(const fm_q31 *x, fm_q31 *y, uint32_t n) {
  fd_fir_q31(&fir.f, x, y, n);
}
fm_q31 fir_step(fm_q31 x) { return fd_fir_sample_q31(&fir.f, x); }
void fir_reset(void) { fd_fir_reset_q31(&fir.f); }
uint32_t decim_run(const fm_q15 *x, fm_q15 *y, uint32_t n) {
  return fd_fir_decim_q15(&decim.d, x, y, n);
}
void bq_run(const fm_q31 *x, fm_q31 *y, uint32_t n) {
  fd_biquad_q31(&bq.f, x, y, n);
}
fm_q31 bq_step(fm_q31 x) {
  fm_q31 y;
  fd_biquad_q31(&bq.f, &x, &y, 1U);
  return y;
}
void bq_reset(void) { fd_biquad_reset_q31(&bq.f); }
void movavg_run(const fm_q31 *x, fm_q31 *y, uint32_t n) {
  fd_movavg_q31(&avg.m, x, y, n);
}
void lms_run(const fm_q15 *x, const fm_q15 *d, fm_q15 *y, fm_q15 *e,
             uint32_t n) {
  fd_lms_q15(&lms.f, x, d, y, e, n);
}
void goertzel_feed(const fm_q15 *x, uint32_t n) {
  fd_goertzel_q15(&goertzel, x, n);
}
uint64_t goertzel_power(void) { return fd_goertzel_power(&goertzel); }
void nco_run(fm_q15 *s, fm_q15 *c, uint32_t n) { fd_nco_q15(&nco, s, c, n); }
bool cobs_feed(uint8_t b, size_t *len) {
  return fu_cobs_rx_byte(&cobs.rx, b, len);
}
fm_q16 pid_q16_step(fm_q16 sp, fm_q16 pv) {
  return fm_pid_q16(&pid_q16, sp, pv);
}
float pid_f32_step(float sp, float pv) { return fm_pid_f32(&pid_f32, sp, pv); }
void rfft_forward(float *x) { fd_rfft_f32(x, 256U, RFFT_WORK); }

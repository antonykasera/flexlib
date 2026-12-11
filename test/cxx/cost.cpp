/**
 * @file cost.cpp
 * @brief cost.c's calls made through the C++ classes, compared per function
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "cost.h"
#include "flexlib/flexlib.hpp"

static flexlib::utils::Ring<64> ring;
static flexlib::utils::Queue<uint32_t, 16> queue;
static flexlib::dsp::Fir<fm_q31, 32> fir;
static flexlib::dsp::FirDecim<fm_q15, 31, 4> decim;
static flexlib::dsp::Biquad<fm_q31, 2> bq;
static flexlib::dsp::MovAvg<fm_q31, 8> avg;
static flexlib::dsp::Lms<fm_q15, 16> lms;
static flexlib::dsp::Goertzel goertzel(0U, 0U);
static flexlib::dsp::Nco nco(0U, 0U);
static flexlib::utils::CobsRx<64> cobs;
static flexlib::math::Pid<fm_q16> pid_q16;
static flexlib::math::Pid<float> pid_f32;
static flexlib::dsp::RfftF32<256> rfft;

bool ring_put(uint8_t b) { return ring.put(b); }
bool ring_get(uint8_t *b) { return ring.get(*b); }
size_t ring_write(const void *src, size_t n) { return ring.write(src, n); }
size_t ring_used(void) { return ring.used(); }
bool queue_push(const uint32_t *e) { return queue.push(*e); }
bool queue_pop(uint32_t *e) { return queue.pop(*e); }
void fir_init(void) { fir.init(cost_h); }
void fir_run(const fm_q31 *x, fm_q31 *y, uint32_t n) { fir.process(x, y, n); }
fm_q31 fir_step(fm_q31 x) { return fir.step(x); }
void fir_reset(void) { fir.reset(); }
uint32_t decim_run(const fm_q15 *x, fm_q15 *y, uint32_t n) {
  return decim.process(x, y, n);
}
void bq_run(const fm_q31 *x, fm_q31 *y, uint32_t n) { bq.process(x, y, n); }
fm_q31 bq_step(fm_q31 x) { return bq.step(x); }
void bq_reset(void) { bq.reset(); }
void movavg_run(const fm_q31 *x, fm_q31 *y, uint32_t n) {
  avg.process(x, y, n);
}
void lms_run(const fm_q15 *x, const fm_q15 *d, fm_q15 *y, fm_q15 *e,
             uint32_t n) {
  lms.process(x, d, y, e, n);
}
void goertzel_feed(const fm_q15 *x, uint32_t n) { goertzel.feed(x, n); }
uint64_t goertzel_power(void) { return goertzel.power(); }
void nco_run(fm_q15 *s, fm_q15 *c, uint32_t n) { nco.generate(s, c, n); }
bool cobs_feed(uint8_t b, size_t *len) { return cobs.feed(b, *len); }
fm_q16 pid_q16_step(fm_q16 sp, fm_q16 pv) { return pid_q16.step(sp, pv); }
float pid_f32_step(float sp, float pv) { return pid_f32.step(sp, pv); }
void rfft_forward(float *x) { rfft.forward(x); }

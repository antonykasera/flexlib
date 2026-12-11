/**
 * @file cost.h
 * @brief The functions cost.c and cost.cpp both define
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef COST_H
#define COST_H

#include "fd_biquad.h"
#include "fd_fft.h"
#include "fd_filt.h"
#include "fd_fir.h"
#include "fd_lms.h"
#include "fd_tone.h"
#include "fm_pid.h"
#include "fu_cobs.h"
#include "fu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

bool ring_put(uint8_t b);
bool ring_get(uint8_t *b);
size_t ring_write(const void *src, size_t n);
size_t ring_used(void);
bool queue_push(const uint32_t *e);
bool queue_pop(uint32_t *e);
extern const fm_q31 cost_h[32];

void fir_init(void);
void fir_run(const fm_q31 *x, fm_q31 *y, uint32_t n);
fm_q31 fir_step(fm_q31 x);
void fir_reset(void);
uint32_t decim_run(const fm_q15 *x, fm_q15 *y, uint32_t n);
void bq_run(const fm_q31 *x, fm_q31 *y, uint32_t n);
fm_q31 bq_step(fm_q31 x);
void bq_reset(void);
void movavg_run(const fm_q31 *x, fm_q31 *y, uint32_t n);
void lms_run(const fm_q15 *x, const fm_q15 *d, fm_q15 *y, fm_q15 *e,
             uint32_t n);
void goertzel_feed(const fm_q15 *x, uint32_t n);
uint64_t goertzel_power(void);
void nco_run(fm_q15 *s, fm_q15 *c, uint32_t n);
bool cobs_feed(uint8_t b, size_t *len);
fm_q16 pid_q16_step(fm_q16 sp, fm_q16 pv);
float pid_f32_step(float sp, float pv);
void rfft_forward(float *x);

#ifdef __cplusplus
}
#endif

#endif /* COST_H */

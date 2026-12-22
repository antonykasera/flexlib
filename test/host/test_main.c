/**
 * @file test_main.c
 * @brief Host-side test runner
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#include "test_assert.h"
#include <stdlib.h>

const char *test_filter = NULL;
unsigned test_shard = 0U, test_shards = 1U, tests_seen = 0U;
unsigned tests_run = 0;
unsigned tests_failed = 0;
unsigned checks_failed = 0;
jmp_buf *test_trap_at = NULL;

void test_trap(const char *file, int line) {
  if (test_trap_at != NULL) {
    longjmp(*test_trap_at, 1);
  }
  printf("FX_ASSERT failed at %s:%d\n", file, line);
  fflush(stdout);
  abort();
}

int test_summary(void) {
  printf("\n%u tests, %u failed, %u checks failed\n", tests_run, tests_failed,
         checks_failed);
  return tests_failed == 0 ? 0 : 1;
}

/* --- harness (test_harness.c) --- */
void test_rng_reproducible(void);
void test_stats_tracks_max_mean_bias(void);
void test_harness_traps(void);
void test_ulp_err_f32(void);

/* --- DSP references (test_ref_dsp.c) --- */
void test_snr_stats(void);
void test_ref_fir_conv_corr(void);
void test_ref_biquad(void);
void test_ref_dft(void);
void test_ref_window_resample(void);

/* --- fd_vec (test_fd_vec.c) --- */
void test_fd_vec_binary(void);
void test_fd_vec_in_place(void);
void test_fd_vec_unary(void);
void test_fd_vec_convert(void);
void test_fd_vec_db(void);
void test_fd_vec_stats(void);
void test_fd_vec_complex(void);
void test_fd_vec_wide(void);
void test_fd_vec_cdot_long(void);

/* --- fd_fir (test_fd_fir.c) --- */
void test_fd_fir_q15(void);
void test_fd_fir_q31(void);
void test_fd_fir_decim(void);
void test_fd_fir_interp(void);
void test_fd_fir_interp_gain2(void);
void test_fd_fir_multirate_reset(void);
void test_fd_fir_design(void);

/* --- fd_biquad, fd_filt (test_fd_biquad.c) --- */
void test_fd_biquad_q31(void);
void test_fd_biquad_q15(void);
void test_fd_biquad_gain4(void);
void test_fd_biquad_split(void);
void test_fd_biquad_design(void);
void test_fd_biquad_ef(void);
void test_fd_filt(void);
void test_fd_filt_reset(void);
void test_fd_biquad_edges(void);

/* --- fd_window (test_fd_window.c) --- */
void test_fd_window(void);
void test_fd_window_param(void);
void test_fd_window_gains(void);

/* --- fd_mfcc (test_fd_mfcc.c) --- */
void test_fd_mel_design(void);
void test_fd_mel_init_range(void);
void test_fd_mel_sums(void);
void test_fd_log(void);
void test_fd_dct2(void);

/* --- fd_tone, fd_noise (test_fd_tone.c) --- */
void test_fd_goertzel(void);
void test_fd_nco(void);
void test_fd_osc(void);
void test_fd_noise(void);
void test_fd_window_edges(void);
void test_fd_tone_edges(void);

/* --- fd_fft (test_fd_fft.c) --- */
void test_fd_fft_scan(void);
void test_fd_fft_twiddles(void);
void test_fd_fft_model(void);
void test_fd_fft_real_model(void);
void test_fd_fft_bounds(void);
void test_fd_fft_accuracy(void);
void test_fd_fft_shift_invariance(void);
void test_fd_fft_round_trip(void);
void test_fd_fft_edges(void);
void test_fd_fft_rescale(void);
void test_fd_fft_db(void);

/* --- fd_corr (test_fd_corr.c) --- */
void test_fd_corr_q15(void);
void test_fd_corr_windows(void);
void test_fd_corr_q31(void);
void test_fd_corr_sum_rule(void);
void test_fd_corr_long(void);
void test_fd_corr_conv_reversed(void);
void test_fd_corr_autocorr(void);
void test_fd_corr_peak(void);
void test_fd_corr_levinson(void);
void test_fd_corr_fft(void);

/* --- fd_lms (test_fd_lms.c) --- */
void test_fd_lms_q15(void);
void test_fd_lms_converge(void);
void test_fd_lms_q31(void);
void test_fd_lms_ties(void);

/* --- fd_resample (test_fd_resample.c) --- */
void test_fd_resample_oracle(void);
void test_fd_resample_large(void);
void test_fd_resample_reset(void);
void test_fd_resample_design(void);
void test_fd_resample_halfband_decim(void);
void test_fd_resample_halfband_interp(void);
void test_fd_resample_halfband_design(void);
void test_fd_resample_cic(void);
void test_fd_resample_cic_edges(void);
void test_fd_resample_cic_comp(void);

/* --- fd_bfp (test_fd_bfp.c) --- */
void test_fd_bfp_blocks(void);
void test_fd_bfp_edges(void);
void test_fd_bfp_sampled(void);
void test_fd_bfp_s64(void);

/* --- fd_fir_f32 (test_fd_fir_f32.c) --- */
void test_fd_fir_f32_bound(void);
void test_fd_fir_f32_coefs(void);
void test_fd_fir_f32_nonfinite(void);
void test_fd_fir_f32_state(void);
void test_fd_fir_f32_coef_exp(void);
void test_fd_fir_f32_exp_schedule(void);

/* --- fd_corr float (test_fd_corr_f32.c) --- */
void test_fd_corr_f32_model(void);
void test_fd_corr_f32_integers(void);
void test_fd_corr_f32_conv_reversed(void);
void test_fd_corr_f32_edges(void);
void test_fd_corr_f32_short_exp(void);

/* --- fd_vec, fd_fft float (test_fd_f32.c) --- */
void test_fd_f32_sums(void);
void test_fd_f32_sums_edges(void);
void test_fd_f32_fft(void);
void test_fd_f32_fft_nonfinite(void);
void test_fd_f32_rfft(void);
void test_fd_f32_biquad(void);
void test_fd_f32_biquad_edges(void);
void test_fd_f32_elementwise(void);

/* --- arch (test_fx_arch.c) --- */
void test_fx_clz_ctz(void);
void test_fx_rbit_rev(void);
void test_fx_ssat(void);
void test_fx_usat(void);
void test_fx_multiplies(void);
void test_fx_packed(void);
void test_fx_version(void);

/* --- fu_bits (test_fu_bits.c) --- */
void test_fu_counts_edges(void);
void test_fu_counts_random(void);
void test_fu_is_pow2(void);
void test_fu_reversal(void);
void test_fu_load_store(void);
void test_fu_sext(void);

/* --- fu_fmt (test_fu_fmt.c) --- */
void test_fu_fmt_u32(void);
void test_fu_fmt_i32(void);
void test_fu_fmt_hex32(void);
void test_fu_fmt_q16(void);
void test_fu_fmt_f32(void);
void test_fu_snprintf(void);

/* --- fu_crc (test_fu_crc.c) --- */
void test_fu_crc_check_values(void);
void test_fu_crc_vs_bitwise(void);
void test_fu_crc_chaining(void);

/* --- fu_ring (test_fu_ring.c) --- */
void test_fu_ring_vs_model(void);
void test_fu_queue_vs_model(void);
void test_fu_ring_from_dma(void);

/* --- fu_parse (test_fu_parse.c) --- */
void test_fu_parse_edges(void);
void test_fu_parse_q16_vs_exact(void);
void test_fu_parse_round_trips(void);
void test_fu_parse_q16_ties(void);

/* --- fu_cobs (test_fu_cobs.c) --- */
void test_fu_cobs_vectors(void);
void test_fu_cobs_random(void);
void test_fu_cobs_malformed(void);
void test_fu_cobs_rx(void);

/* --- fu_debounce (test_fu_debounce.c) --- */
void test_fu_debounce32_vs_reference(void);
void test_fu_debounce_vs_reference(void);
void test_fu_debounce_glitch(void);

/* --- fu_rand (test_fu_rand.c) --- */
void test_fu_rand_known_answers(void);
void test_fu_rand_below(void);

/* --- fm_fixed (test_fm_fixed.c) --- */
void test_fm_fixed_arith(void);
void test_fm_fixed_convert(void);

/* --- fm_sqrt (test_fm_sqrt.c) --- */
void test_fm_isqrt(void);
void test_fm_sqrt_fixed(void);

/* --- fm_div (test_fm_div.c) --- */
void test_fm_div_q15(void);
void test_fm_div_q31_q16(void);
void test_fm_div_near_half(void);
void test_fm_recip_q16(void);

/* --- fm_trig (test_fm_trig.c) --- */
void test_fm_trig_q15(void);
void test_fm_trig_q31(void);

/* --- fm_atan (test_fm_atan.c) --- */
void test_fm_atan2_q15(void);
void test_fm_asin_q15(void);
void test_fm_atan_q31(void);

/* --- fm_exp (test_fm_exp.c) --- */
void test_fm_log(void);
void test_fm_exp(void);
void test_fm_pow(void);

/* --- fm_float (test_fm_float.c) --- */
void test_fm_sqrtf(void);
void test_fm_recipf(void);
void test_fm_rsqrtf(void);
void test_fm_sinf_cosf(void);
void test_fm_atan2f(void);
void test_fm_asinf_acosf(void);
void test_fm_log2f_logf(void);
void test_fm_exp2f_expf(void);

/* --- fm_linalg (test_fm_linalg.c) --- */
void test_fm_linalg_q31(void);
void test_fm_linalg_f32(void);

/* --- fm_quat (test_fm_quat.c) --- */
void test_fm_quat(void);

/* --- fm_pid (test_fm_pid.c) --- */
void test_fm_pid_q16(void);
void test_fm_pid_f32(void);

/* --- fnn_quant (test_fnn_quant.c) --- */
void test_fnn_requant_grid(void);
void test_fnn_requant_ties(void);
void test_fnn_requant_block(void);
void test_fnn_clamp(void);
void test_fnn_quant_from_scale(void);
void test_fnn_quant_from_tflite(void);

/* --- fnn_dense (test_fnn_dense.c) --- */
void test_fnn_dense_random(void);
void test_fnn_dense_extremes(void);
void test_fnn_dense_wrap(void);
void test_fnn_dense_edges(void);
void test_fnn_dense_misuse(void);
void test_fnn_dense_pack(void);

/* --- fnn_lut (test_fnn_lut.c) --- */
void test_fnn_lut_build(void);
void test_fnn_lut_build_edges(void);
void test_fnn_lut_apply(void);

/* --- fnn_softmax (test_fnn_softmax.c) --- */
void test_fnn_softmax_build(void);
void test_fnn_softmax_random(void);
void test_fnn_softmax_edges(void);
void test_fnn_softmax_ties(void);
void test_fnn_softmax_misuse(void);
void test_fnn_argmax(void);

/* --- fnn_convert (test_fnn_convert.c) --- */
void test_fnn_quantize_q15(void);
void test_fnn_quantize_q31(void);
void test_fnn_quantize_f32(void);
void test_fnn_dequantize_q15(void);
void test_fnn_dequantize_f32(void);
void test_fnn_convert_zero_point(void);

/* --- fnn_conv (test_fnn_conv.c) --- */
void test_fnn_conv_random(void);
void test_fnn_conv_shapes(void);
void test_fnn_conv_check(void);

/* --- sub-byte fnn_conv (test_fnn_conv_sub.c) --- */
void test_fnn_conv_s4_random(void);
void test_fnn_conv_s2_random(void);
void test_fnn_conv_pack_sub(void);

/* --- fnn_dwconv (test_fnn_dwconv.c) --- */
void test_fnn_dwconv_random(void);
void test_fnn_dwconv_shapes(void);
void test_fnn_dwconv_3x3(void);
void test_fnn_dwconv_no_bias(void);
void test_fnn_dwconv_check(void);

/* --- fnn_fused (test_fnn_fused.c) --- */
void test_fnn_dwpw_random(void);
void test_fnn_dwpw_check(void);
void test_fnn_convpool_random(void);
void test_fnn_convpool_check(void);

/* --- fnn_stream (test_fnn_stream.c) --- */
void test_fnn_stream_random(void);
void test_fnn_stream_push(void);
void test_fnn_stream_conv1d_check(void);

/* --- fnn_pool (test_fnn_pool.c) --- */
void test_fnn_pool_random(void);
void test_fnn_pool_shapes(void);
void test_fnn_pool_check(void);
void test_fnn_mean_random(void);
void test_fnn_mean_shapes(void);

/* --- fnn_elem, fnn_shape (test_fnn_elem.c) --- */
void test_fnn_add_pairs(void);
void test_fnn_add_random(void);
void test_fnn_add_ties(void);
void test_fnn_add_init(void);
void test_fnn_concat(void);

int main(int argc, char **argv) {
  for (int i = 1; i < argc; i++) {
    if (sscanf(argv[i], "--shard=%u/%u", &test_shard, &test_shards) == 2) {
      if (test_shards == 0U || test_shard >= test_shards) {
        printf("bad shard %s\n", argv[i]);
        return 2;
      }
    } else {
      test_filter = argv[i];
    }
  }
  TEST_RUN(test_rng_reproducible);
  TEST_RUN(test_stats_tracks_max_mean_bias);
  TEST_RUN(test_harness_traps);
  TEST_RUN(test_ulp_err_f32);
  TEST_RUN(test_snr_stats);
  TEST_RUN(test_ref_fir_conv_corr);
  TEST_RUN(test_ref_biquad);
  TEST_RUN(test_ref_dft);
  TEST_RUN(test_ref_window_resample);
  TEST_RUN(test_fd_vec_binary);
  TEST_RUN(test_fd_vec_in_place);
  TEST_RUN(test_fd_vec_unary);
  TEST_RUN(test_fd_vec_convert);
  TEST_RUN(test_fd_vec_db);
  TEST_RUN(test_fd_vec_stats);
  TEST_RUN(test_fd_vec_complex);
  TEST_RUN(test_fd_vec_wide);
  TEST_RUN(test_fd_vec_cdot_long);
  TEST_RUN(test_fd_fir_q15);
  TEST_RUN(test_fd_fir_q31);
  TEST_RUN(test_fd_fir_decim);
  TEST_RUN(test_fd_fir_interp);
  TEST_RUN(test_fd_fir_interp_gain2);
  TEST_RUN(test_fd_fir_multirate_reset);
  TEST_RUN(test_fd_fir_design);
  TEST_RUN(test_fd_biquad_q31);
  TEST_RUN(test_fd_biquad_q15);
  TEST_RUN(test_fd_biquad_gain4);
  TEST_RUN(test_fd_biquad_split);
  TEST_RUN(test_fd_biquad_design);
  TEST_RUN(test_fd_biquad_ef);
  TEST_RUN(test_fd_filt);
  TEST_RUN(test_fd_filt_reset);
  TEST_RUN(test_fd_biquad_edges);
  TEST_RUN(test_fd_window);
  TEST_RUN(test_fd_window_param);
  TEST_RUN(test_fd_window_gains);
  TEST_RUN(test_fd_goertzel);
  TEST_RUN(test_fd_nco);
  TEST_RUN(test_fd_osc);
  TEST_RUN(test_fd_noise);
  TEST_RUN(test_fd_window_edges);
  TEST_RUN(test_fd_mel_design);
  TEST_RUN(test_fd_mel_init_range);
  TEST_RUN(test_fd_mel_sums);
  TEST_RUN(test_fd_log);
  TEST_RUN(test_fd_dct2);
  TEST_RUN(test_fd_tone_edges);
  TEST_RUN(test_fd_fft_scan);
  TEST_RUN(test_fd_fft_twiddles);
  TEST_RUN(test_fd_fft_model);
  TEST_RUN(test_fd_fft_real_model);
  TEST_RUN(test_fd_fft_bounds);
  TEST_RUN(test_fd_fft_accuracy);
  TEST_RUN(test_fd_fft_shift_invariance);
  TEST_RUN(test_fd_fft_round_trip);
  TEST_RUN(test_fd_fft_edges);
  TEST_RUN(test_fd_fft_rescale);
  TEST_RUN(test_fd_fft_db);
  TEST_RUN(test_fd_corr_q15);
  TEST_RUN(test_fd_corr_windows);
  TEST_RUN(test_fd_corr_q31);
  TEST_RUN(test_fd_corr_sum_rule);
  TEST_RUN(test_fd_corr_long);
  TEST_RUN(test_fd_corr_conv_reversed);
  TEST_RUN(test_fd_corr_autocorr);
  TEST_RUN(test_fd_corr_peak);
  TEST_RUN(test_fd_corr_levinson);
  TEST_RUN(test_fd_corr_fft);
  TEST_RUN(test_fd_lms_q15);
  TEST_RUN(test_fd_lms_converge);
  TEST_RUN(test_fd_lms_q31);
  TEST_RUN(test_fd_lms_ties);
  TEST_RUN(test_fd_resample_oracle);
  TEST_RUN(test_fd_resample_large);
  TEST_RUN(test_fd_resample_reset);
  TEST_RUN(test_fd_resample_design);
  TEST_RUN(test_fd_resample_halfband_decim);
  TEST_RUN(test_fd_resample_halfband_interp);
  TEST_RUN(test_fd_resample_halfband_design);
  TEST_RUN(test_fd_resample_cic);
  TEST_RUN(test_fd_resample_cic_edges);
  TEST_RUN(test_fd_resample_cic_comp);
  TEST_RUN(test_fd_bfp_blocks);
  TEST_RUN(test_fd_bfp_edges);
  TEST_RUN(test_fd_bfp_sampled);
  TEST_RUN(test_fd_bfp_s64);
  TEST_RUN(test_fd_fir_f32_bound);
  TEST_RUN(test_fd_fir_f32_coefs);
  TEST_RUN(test_fd_fir_f32_nonfinite);
  TEST_RUN(test_fd_fir_f32_state);
  TEST_RUN(test_fd_fir_f32_coef_exp);
  TEST_RUN(test_fd_fir_f32_exp_schedule);
  TEST_RUN(test_fd_corr_f32_model);
  TEST_RUN(test_fd_corr_f32_integers);
  TEST_RUN(test_fd_corr_f32_conv_reversed);
  TEST_RUN(test_fd_corr_f32_edges);
  TEST_RUN(test_fd_corr_f32_short_exp);
  TEST_RUN(test_fd_f32_sums);
  TEST_RUN(test_fd_f32_sums_edges);
  TEST_RUN(test_fd_f32_fft);
  TEST_RUN(test_fd_f32_fft_nonfinite);
  TEST_RUN(test_fd_f32_rfft);
  TEST_RUN(test_fd_f32_biquad);
  TEST_RUN(test_fd_f32_biquad_edges);
  TEST_RUN(test_fd_f32_elementwise);

  TEST_RUN(test_fx_clz_ctz);
  TEST_RUN(test_fx_rbit_rev);
  TEST_RUN(test_fx_ssat);
  TEST_RUN(test_fx_usat);
  TEST_RUN(test_fx_multiplies);
  TEST_RUN(test_fx_packed);
  TEST_RUN(test_fx_version);

  TEST_RUN(test_fu_counts_edges);
  TEST_RUN(test_fu_counts_random);
  TEST_RUN(test_fu_is_pow2);
  TEST_RUN(test_fu_reversal);
  TEST_RUN(test_fu_load_store);
  TEST_RUN(test_fu_sext);

  TEST_RUN(test_fu_fmt_u32);
  TEST_RUN(test_fu_fmt_i32);
  TEST_RUN(test_fu_fmt_hex32);
  TEST_RUN(test_fu_fmt_q16);
  TEST_RUN(test_fu_fmt_f32);
  TEST_RUN(test_fu_snprintf);

  TEST_RUN(test_fu_crc_check_values);
  TEST_RUN(test_fu_crc_vs_bitwise);
  TEST_RUN(test_fu_crc_chaining);

  TEST_RUN(test_fu_ring_vs_model);
  TEST_RUN(test_fu_queue_vs_model);
  TEST_RUN(test_fu_ring_from_dma);

  TEST_RUN(test_fu_parse_edges);
  TEST_RUN(test_fu_parse_q16_vs_exact);
  TEST_RUN(test_fu_parse_round_trips);
  TEST_RUN(test_fu_parse_q16_ties);

  TEST_RUN(test_fu_cobs_vectors);
  TEST_RUN(test_fu_cobs_random);
  TEST_RUN(test_fu_cobs_malformed);
  TEST_RUN(test_fu_cobs_rx);

  TEST_RUN(test_fu_debounce32_vs_reference);
  TEST_RUN(test_fu_debounce_vs_reference);
  TEST_RUN(test_fu_debounce_glitch);

  TEST_RUN(test_fu_rand_known_answers);
  TEST_RUN(test_fu_rand_below);

  TEST_RUN(test_fm_fixed_arith);
  TEST_RUN(test_fm_fixed_convert);

  TEST_RUN(test_fm_isqrt);
  TEST_RUN(test_fm_sqrt_fixed);

  TEST_RUN(test_fm_div_q15);
  TEST_RUN(test_fm_div_q31_q16);
  TEST_RUN(test_fm_div_near_half);
  TEST_RUN(test_fm_recip_q16);

  TEST_RUN(test_fm_trig_q15);
  TEST_RUN(test_fm_trig_q31);

  TEST_RUN(test_fm_atan2_q15);
  TEST_RUN(test_fm_asin_q15);
  TEST_RUN(test_fm_atan_q31);

  TEST_RUN(test_fm_log);
  TEST_RUN(test_fm_exp);
  TEST_RUN(test_fm_pow);

  TEST_RUN(test_fm_sqrtf);
  TEST_RUN(test_fm_recipf);
  TEST_RUN(test_fm_rsqrtf);
  TEST_RUN(test_fm_sinf_cosf);
  TEST_RUN(test_fm_atan2f);
  TEST_RUN(test_fm_asinf_acosf);
  TEST_RUN(test_fm_log2f_logf);
  TEST_RUN(test_fm_exp2f_expf);
  TEST_RUN(test_fm_linalg_q31);
  TEST_RUN(test_fm_linalg_f32);
  TEST_RUN(test_fm_quat);
  TEST_RUN(test_fm_pid_q16);
  TEST_RUN(test_fm_pid_f32);
  TEST_RUN(test_fnn_requant_grid);
  TEST_RUN(test_fnn_requant_ties);
  TEST_RUN(test_fnn_requant_block);
  TEST_RUN(test_fnn_clamp);
  TEST_RUN(test_fnn_quant_from_scale);
  TEST_RUN(test_fnn_quant_from_tflite);
  TEST_RUN(test_fnn_dense_random);
  TEST_RUN(test_fnn_dense_extremes);
  TEST_RUN(test_fnn_dense_wrap);
  TEST_RUN(test_fnn_dense_edges);
  TEST_RUN(test_fnn_dense_misuse);
  TEST_RUN(test_fnn_dense_pack);
  TEST_RUN(test_fnn_lut_build);
  TEST_RUN(test_fnn_lut_build_edges);
  TEST_RUN(test_fnn_lut_apply);
  TEST_RUN(test_fnn_softmax_build);
  TEST_RUN(test_fnn_softmax_random);
  TEST_RUN(test_fnn_softmax_edges);
  TEST_RUN(test_fnn_softmax_ties);
  TEST_RUN(test_fnn_softmax_misuse);
  TEST_RUN(test_fnn_argmax);
  TEST_RUN(test_fnn_quantize_q15);
  TEST_RUN(test_fnn_quantize_q31);
  TEST_RUN(test_fnn_quantize_f32);
  TEST_RUN(test_fnn_dequantize_q15);
  TEST_RUN(test_fnn_dequantize_f32);
  TEST_RUN(test_fnn_convert_zero_point);
  TEST_RUN(test_fnn_conv_random);
  TEST_RUN(test_fnn_conv_shapes);
  TEST_RUN(test_fnn_conv_check);
  TEST_RUN(test_fnn_conv_s4_random);
  TEST_RUN(test_fnn_conv_s2_random);
  TEST_RUN(test_fnn_conv_pack_sub);
  TEST_RUN(test_fnn_dwconv_random);
  TEST_RUN(test_fnn_dwconv_shapes);
  TEST_RUN(test_fnn_dwconv_3x3);
  TEST_RUN(test_fnn_dwconv_no_bias);
  TEST_RUN(test_fnn_dwconv_check);
  TEST_RUN(test_fnn_dwpw_random);
  TEST_RUN(test_fnn_dwpw_check);
  TEST_RUN(test_fnn_convpool_random);
  TEST_RUN(test_fnn_convpool_check);
  TEST_RUN(test_fnn_stream_random);
  TEST_RUN(test_fnn_stream_push);
  TEST_RUN(test_fnn_stream_conv1d_check);
  TEST_RUN(test_fnn_pool_random);
  TEST_RUN(test_fnn_pool_shapes);
  TEST_RUN(test_fnn_pool_check);
  TEST_RUN(test_fnn_mean_random);
  TEST_RUN(test_fnn_mean_shapes);
  TEST_RUN(test_fnn_add_pairs);
  TEST_RUN(test_fnn_add_random);
  TEST_RUN(test_fnn_add_ties);
  TEST_RUN(test_fnn_add_init);
  TEST_RUN(test_fnn_concat);

  return TEST_SUMMARY();
}

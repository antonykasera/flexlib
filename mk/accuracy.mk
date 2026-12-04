# flexmath, flexdsp and the CMSIS-DSP functions they replace, against references

FLEX_DIR      ?= third_party/flex
CMSIS_DSP_DIR ?= third_party/cmsis-dsp

ACC_BUILD = $(BUILD)/accuracy
ACC_CMSIS = $(addprefix $(CMSIS_DSP_DIR)/Source/, \
              BasicMathFunctions/arm_mult_q15.c \
              BasicMathFunctions/arm_mult_q31.c \
              SupportFunctions/arm_float_to_q15.c \
              SupportFunctions/arm_q31_to_float.c \
              FastMathFunctions/arm_sqrt_q15.c \
              FastMathFunctions/arm_sqrt_q31.c \
              FastMathFunctions/arm_sin_q15.c \
              FastMathFunctions/arm_sin_q31.c \
              FastMathFunctions/arm_sin_f32.c \
              FastMathFunctions/arm_cos_f32.c \
              FastMathFunctions/arm_divide_q15.c \
              FastMathFunctions/arm_divide_q31.c \
              FastMathFunctions/arm_atan2_q15.c \
              FastMathFunctions/arm_atan2_q31.c \
              FastMathFunctions/arm_atan2_f32.c \
              FastMathFunctions/arm_vlog_q15.c \
              FastMathFunctions/arm_vlog_q31.c \
              MatrixFunctions/arm_mat_mult_q31.c \
              MatrixFunctions/arm_mat_mult_f32.c \
              QuaternionMathFunctions/arm_quaternion_product_single_f32.c \
              QuaternionMathFunctions/arm_quaternion_normalize_f32.c \
              BasicMathFunctions/arm_abs_q15.c \
              BasicMathFunctions/arm_abs_q31.c \
              BasicMathFunctions/arm_scale_q15.c \
              BasicMathFunctions/arm_dot_prod_q31.c \
              SupportFunctions/arm_q31_to_q15.c \
              StatisticsFunctions/arm_power_q31.c \
              StatisticsFunctions/arm_rms_q15.c \
              StatisticsFunctions/arm_var_q15.c \
              StatisticsFunctions/arm_std_q15.c \
              ComplexMathFunctions/arm_cmplx_mag_q15.c \
              ComplexMathFunctions/arm_cmplx_mult_cmplx_q15.c \
              FilteringFunctions/arm_conv_q15.c \
              FilteringFunctions/arm_conv_fast_q15.c \
              FilteringFunctions/arm_conv_q31.c \
              FilteringFunctions/arm_correlate_q15.c \
              FilteringFunctions/arm_lms_q15.c \
              FilteringFunctions/arm_lms_init_q15.c \
              FilteringFunctions/arm_lms_q31.c \
              FilteringFunctions/arm_lms_init_q31.c \
              FilteringFunctions/arm_levinson_durbin_q31.c \
              FilteringFunctions/arm_fir_interpolate_q15.c \
              FilteringFunctions/arm_fir_interpolate_init_q15.c \
              FilteringFunctions/arm_fir_interpolate_q31.c \
              FilteringFunctions/arm_fir_interpolate_init_q31.c \
              FilteringFunctions/arm_fir_q15.c \
              FilteringFunctions/arm_fir_fast_q15.c \
              FilteringFunctions/arm_fir_init_q15.c \
              FilteringFunctions/arm_fir_q31.c \
              FilteringFunctions/arm_fir_fast_q31.c \
              FilteringFunctions/arm_fir_init_q31.c \
              FilteringFunctions/arm_fir_f32.c \
              FilteringFunctions/arm_conv_f32.c \
              FilteringFunctions/arm_correlate_f32.c \
              FilteringFunctions/arm_biquad_cascade_df2T_f32.c \
              FilteringFunctions/arm_biquad_cascade_df2T_init_f32.c \
              BasicMathFunctions/arm_dot_prod_f32.c \
              StatisticsFunctions/arm_power_f32.c \
              StatisticsFunctions/arm_mean_f32.c \
              StatisticsFunctions/arm_rms_f32.c \
              TransformFunctions/arm_cfft_f32.c \
              TransformFunctions/arm_cfft_radix8_f32.c \
              TransformFunctions/arm_cfft_init_f32.c \
              TransformFunctions/arm_rfft_fast_f32.c \
              TransformFunctions/arm_rfft_fast_init_f32.c \
              FilteringFunctions/arm_fir_init_f32.c \
              FilteringFunctions/arm_biquad_cascade_df1_q15.c \
              FilteringFunctions/arm_biquad_cascade_df1_init_q15.c \
              FilteringFunctions/arm_biquad_cascade_df1_q31.c \
              FilteringFunctions/arm_biquad_cascade_df1_fast_q31.c \
              FilteringFunctions/arm_biquad_cascade_df1_init_q31.c \
              FilteringFunctions/arm_biquad_cascade_df1_32x64_q31.c \
              FilteringFunctions/arm_biquad_cascade_df1_32x64_init_q31.c \
              TransformFunctions/arm_cfft_q15.c \
              TransformFunctions/arm_cfft_q31.c \
              TransformFunctions/arm_cfft_radix4_q15.c \
              TransformFunctions/arm_cfft_radix4_q31.c \
              TransformFunctions/arm_bitreversal.c \
              TransformFunctions/arm_bitreversal2.c \
              TransformFunctions/arm_cfft_init_q15.c \
              TransformFunctions/arm_cfft_init_q31.c \
              TransformFunctions/arm_rfft_q15.c \
              TransformFunctions/arm_rfft_init_q15.c \
              TransformFunctions/arm_rfft_q31.c \
              TransformFunctions/arm_rfft_init_q31.c \
              BasicMathFunctions/arm_shift_q15.c \
              BasicMathFunctions/arm_shift_q31.c \
              CommonTables/arm_const_structs.c \
              CommonTables/arm_common_tables.c)
ACC_CMSIS_INC = -isystem $(CMSIS_DSP_DIR)/Include \
                -isystem $(CMSIS_DSP_DIR)/PrivateInclude -isystem $(FLEX_DIR)/cmsis/inc

ACC_OUT ?= docs/accuracy.md

accuracy:
	@mkdir -p $(ACC_BUILD)
	@for f in $(ACC_CMSIS); do \
		$(HOST_CC) -O2 -w $(ACC_CMSIS_INC) -c $$f \
			-o $(ACC_BUILD)/$$(basename $$f .c).o || exit 1; \
	done
	$(HOST_CC) $(STD) $(WARN) $(WERROR) -O2 $(ACC_DEFS) $(LIB_INC) -Itest/host $(ACC_CMSIS_INC) \
		test/accuracy/accuracy.c test/host/test_stats.c test/host/ref_dsp.c $(LIB_SRCS) \
		$(patsubst %.c,$(ACC_BUILD)/%.o,$(notdir $(ACC_CMSIS))) -lm \
		-o $(ACC_BUILD)/accuracy
	./$(ACC_BUILD)/accuracy > $(ACC_OUT)

# accuracy-fpu runs these checks on the FPU paths, emulated on the host
accuracy-fpu:
	$(MAKE) --no-print-directory accuracy ACC_DEFS=-DFX_EMULATE_FPU \
		ACC_BUILD=$(BUILD)/accuracy-fpu ACC_OUT=docs/accuracy-fpu.md

.PHONY: accuracy accuracy-fpu

LINT_FLAGS   = $(STD) $(WARN) -Wpedantic -Werror -fsyntax-only
LINT_HEADERS = $(wildcard arch/*.h internal/*.h utils/include/*.h math/include/*.h \
                          dsp/include/*.h nn/include/*.h utils/src/*.h \
                          math/src/*.h dsp/src/*.h nn/src/*.h) bench/core/bench.h

lint:
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) $(LIB_INC) $(BENCH_INC) $(CROSS_SRCS) \
		$(BENCH_PORTABLE) bench/core/golden.c bench/core/golden_fpu.c
	$(HOST_CC) $(LINT_FLAGS) $(LIB_INC) $(LIB_PRIV) -Itest/host $(wildcard test/host/*.c)
	$(HOST_CC) $(LINT_FLAGS) -DBENCH_HOST $(LIB_INC) $(BENCH_INC) \
		$(BENCH_PORTABLE) bench/core/golden_gen.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFU_CRC_SMALL $(LIB_INC) utils/src/fu_crc.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFM_LUT_IN_RAM $(LIB_INC) math/src/fm_tables.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFD_FFT_MAX=4096 -DFD_LUT_IN_RAM $(LIB_INC) \
		dsp/src/fd_fft.c dsp/src/fd_rfft.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFNN_ROUNDING=FNN_ROUND_AWAY $(LIB_INC) nn/src/*.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFNN_ROUNDING=FNN_ROUND_GEMMLOWP $(LIB_INC) nn/src/*.c
	$(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) -DFNN_ROUNDING=FNN_ROUND_TFLITE $(LIB_INC) nn/src/*.c
	@for h in $(LINT_HEADERS); do \
		echo "  header $$h"; \
		printf '#include "%s"\ntypedef int lint_tu;\n' $$h | $(ARM_CC) $(M3_FLAGS) $(LINT_FLAGS) $(LIB_INC) \
			-I. -x c - || exit 1; \
	done
	@for cc in $(ARM_CC) $(HOST_CC); do \
		printf '#include "fx_arch.h"\nFX_DEPRECATED("use g") int f(void);\nint g(void) { return f(); }\n' | \
			$$cc $(STD) $(LIB_INC) -fsyntax-only -x c - 2>&1 | grep -q 'use g' || \
			{ echo "lint: $$cc compiled a call to an FX_DEPRECATED function without a warning"; exit 1; }; \
	done

.PHONY: lint

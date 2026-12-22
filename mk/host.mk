HOST_BUILD  = $(BUILD)/host-$(HOST_CC)
SANITIZE    = -g -fsanitize=address,undefined -fno-sanitize-recover=undefined \
              -fno-omit-frame-pointer
HOST_CFLAGS = $(STD) $(WARN) $(WERROR) -O2 $(SANITIZE) $(LIB_INC) $(LIB_PRIV) -Itest/host \
              -include test/host/test_trap.h
TEST_SRCS   = $(wildcard test/host/*.c) $(LIB_SRCS)

HOST_RUNNERS           = all crc_small dsp nn_dsp tflite_dsp fpu fft4096 round_away round_gemmlowp round_tflite
HOST_SHARDS_all        = 0 1 2 3 4 5 6 7 8 9 10 11
HOST_SHARDS_dsp        = 0 1 2
HOST_DEFS_crc_small    = -DFU_CRC_SMALL
HOST_TESTS_crc_small   = fu_crc
HOST_DEFS_dsp          = -DFX_EMULATE_DSP
HOST_TESTS_dsp         = fd_
HOST_DEFS_nn_dsp       = -DFX_EMULATE_DSP
HOST_TESTS_nn_dsp      = fnn_
HOST_DEFS_tflite_dsp   = -DFX_EMULATE_DSP -DFNN_ROUNDING=FNN_ROUND_TFLITE
HOST_TESTS_tflite_dsp  = fnn_
HOST_DEFS_fpu          = -DFX_EMULATE_FPU
HOST_TESTS_fpu         = fm_ fd_
HOST_DEFS_fft4096      = -DFD_FFT_MAX=4096
HOST_TESTS_fft4096     = fd_fft
HOST_DEFS_round_away   = -DFNN_ROUNDING=FNN_ROUND_AWAY
HOST_TESTS_round_away  = fnn_
HOST_DEFS_round_gemmlowp  = -DFNN_ROUNDING=FNN_ROUND_GEMMLOWP
HOST_TESTS_round_gemmlowp = fnn_
HOST_DEFS_round_tflite    = -DFNN_ROUNDING=FNN_ROUND_TFLITE
HOST_TESTS_round_tflite   = fnn_

define HOST_RUNNER
$(HOST_BUILD)/$(1)/%.o: %.c
	@mkdir -p $$(@D)
	$$(HOST_CC) $$(HOST_CFLAGS) $$(HOST_DEFS_$(1)) -MMD -MP -c $$< -o $$@

$(HOST_BUILD)/$(1)/test_runner: $(patsubst %.c,$(HOST_BUILD)/$(1)/%.o,$(TEST_SRCS))
	$$(HOST_CC) $$(HOST_CFLAGS) $$^ -lm -o $$@

endef

define HOST_SHARD
host-test-$(1)-$(2): $(HOST_BUILD)/$(1)/test_runner
	@./$$< $$(HOST_TESTS_$(1)) --shard=$(2)/$(3) > $$<.$(2).log 2>&1 || \
		{ cat $$<.$(2).log; echo "--- $(1) $(2)/$(3) failed ($(HOST_CC))"; exit 1; }
	@echo "  $(1) $(2)/$(3): $$$$(tail -n 1 $$<.$(2).log)"

.PHONY: host-test-$(1)-$(2)
endef

host_shards = $(or $(HOST_SHARDS_$(1)),0)
$(foreach r,$(HOST_RUNNERS),$(eval $(call HOST_RUNNER,$(r))) \
  $(foreach i,$(call host_shards,$(r)), \
    $(eval $(call HOST_SHARD,$(r),$(i),$(words $(call host_shards,$(r)))))))

host-test: $(foreach r,$(HOST_RUNNERS),$(addprefix host-test-$(r)-,$(call host_shards,$(r))))
	@echo "--- Host tests passed ($(HOST_CC)) ---"

-include $(wildcard $(HOST_BUILD)/*/*/*/*.d)

EXH_BUILD        = $(BUILD)/exhaustive
EXH_CFLAGS       = $(STD) $(WARN) $(WERROR) -O2 -fopenmp $(LIB_INC) $(LIB_PRIV)
EXHAUSTIVE_ALL   = $(wildcard test/exhaustive/*.c)
EXHAUSTIVE_SLOW  = $(filter %_slow.c,$(EXHAUSTIVE_ALL))
EXH_BUILDS       = plain fft4096 round_away round_gemmlowp fpu
EXH_DEFS_fft4096        = -DFD_FFT_MAX=4096
EXH_DEFS_round_away     = -DFNN_ROUNDING=FNN_ROUND_AWAY
EXH_DEFS_round_gemmlowp = -DFNN_ROUNDING=FNN_ROUND_GEMMLOWP
EXH_DEFS_fpu            = -DFX_EMULATE_FPU

define EXH_OBJECTS
$(EXH_BUILD)/$(1)/%.o: %.c
	@mkdir -p $$(@D)
	$$(HOST_CC) $$(EXH_CFLAGS) $$(EXH_DEFS_$(1)) -MMD -MP -c $$< -o $$@

$(EXH_BUILD)/$(1)/%: $(EXH_BUILD)/$(1)/test/exhaustive/%.o \
                     $(patsubst %.c,$(EXH_BUILD)/$(1)/%.o,$(LIB_SRCS))
	$$(HOST_CC) -fopenmp $$^ -lm -o $$@
endef
$(foreach b,$(EXH_BUILDS),$(eval $(call EXH_OBJECTS,$(b))))

exh_bins = $(patsubst test/exhaustive/%.c,$(EXH_BUILD)/plain/%,$(1))
EXH_FAST = $(call exh_bins,$(filter-out $(EXHAUSTIVE_SLOW),$(EXHAUSTIVE_ALL))) \
           $(EXH_BUILD)/fft4096/exhaustive_fd_fft \
           $(EXH_BUILD)/round_away/exhaustive_fnn_quant \
           $(EXH_BUILD)/round_gemmlowp/exhaustive_fnn_quant \
           $(EXH_BUILD)/round_away/exhaustive_fnn_convert \
           $(EXH_BUILD)/round_gemmlowp/exhaustive_fnn_convert \
           $(EXH_BUILD)/fpu/exhaustive_float

EXH_SHARD_1 = plain/exhaustive_float plain/exhaustive_fixed plain/exhaustive_sqrt \
              plain/exhaustive_fd_vec
EXH_SHARD_2 = fpu/exhaustive_float plain/exhaustive_fnn_quant plain/exhaustive_div \
              plain/exhaustive_fd_window fft4096/exhaustive_fd_fft
EXH_SHARD_3 = plain/exhaustive_atan plain/exhaustive_parse round_away/exhaustive_fnn_quant \
              plain/exhaustive_fd_corr plain/exhaustive_fmt
EXH_SHARD_4 = $(filter-out $(addprefix $(EXH_BUILD)/,$(EXH_SHARD_1) $(EXH_SHARD_2) \
                $(EXH_SHARD_3)),$(EXH_FAST))
ifeq ($(EXH_SHARD),)
EXH_RUN = $(EXH_FAST)
else ifeq ($(EXH_SHARD),4)
EXH_RUN = $(EXH_SHARD_4)
else ifneq ($(filter 1 2 3,$(EXH_SHARD)),)
EXH_RUN = $(addprefix $(EXH_BUILD)/,$(EXH_SHARD_$(EXH_SHARD)))
ifneq ($(filter-out $(EXH_FAST),$(EXH_RUN)),)
$(error EXH_SHARD_$(EXH_SHARD) names $(filter-out $(EXH_FAST),$(EXH_RUN)), which is not an exhaustive check. Correct the name in mk/host.mk)
endif
else
$(error EXH_SHARD is $(EXH_SHARD). Use 1, 2, 3 or 4)
endif

exhaustive: $(EXH_RUN)
	@set -e; for b in $^; do echo "--- $$b"; ./$$b; done

exhaustive-slow: $(call exh_bins,$(EXHAUSTIVE_SLOW))
	@set -e; for b in $^; do echo "--- $$b"; ./$$b; done

.PRECIOUS: $(EXH_BUILD)/%.o
-include $(wildcard $(EXH_BUILD)/*/*/*/*.d)

.PHONY: host-test exhaustive exhaustive-slow

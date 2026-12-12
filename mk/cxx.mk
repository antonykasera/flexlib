ARM_CXX  = arm-none-eabi-g++
HOST_CXX ?= g++
CXX_DIR  = $(BUILD)/cxx
CXX_STDS = c++11 c++20
CXX_WARN = $(WARN) -Wpedantic $(WERROR)
CXX_OBJS = $(patsubst %.c,$(CXX_DIR)/c/%.o,$(LIB_SRCS))
CXX_HPP  = $(wildcard cxx/include/flexlib/*.hpp cxx/include/flexlib/*/*.hpp)
CXX_TEST = $(basename $(notdir $(wildcard test/cxx/wrap_*.cpp)))
CXX_WRAP = $(CXX_WARN) -fno-exceptions -fno-rtti $(LIB_INC) -Icxx/include
CXX_COST = ring_put ring_get ring_write ring_used queue_push queue_pop \
           fir_init fir_run fir_step fir_reset decim_run bq_run bq_step \
           bq_reset movavg_run lms_run goertzel_feed goertzel_power nco_run \
           cobs_feed pid_q16_step pid_f32_step rfft_forward

$(CXX_DIR)/headers.h: $(filter %.h,$(DOCS_HEADERS))
	@mkdir -p $(dir $@)
	@printf '#include "%s"\n' $(notdir $(filter %.h,$(DOCS_HEADERS))) > $@

# gcc -aux-info lists the declared functions. The libraries' headers appear
# with relative paths, the system headers with absolute ones.
$(CXX_DIR)/fns.inc: $(CXX_DIR)/headers.h
	$(ARM_CC) $(M3_FLAGS) $(STD) $(LIB_INC) -fsyntax-only -aux-info $@.aux -x c $<
	@awk '/^\/\* [^\/]/ && / extern / { s = $$0; sub(/^.* extern /, "", s); \
	  sub(/\(.*/, "", s); n = split(s, w, /[ *]+/); if (w[n] == "") n--; \
	  print "FX_CXX_FN(" w[n] ")" }' $@.aux > $@
	@test -s $@

$(CXX_DIR)/c/%.o: %.c
	@mkdir -p $(dir $@)
	$(HOST_CC) $(STD) $(WARN) $(WERROR) $(LIB_INC) $(LIB_PRIV) -c $< -o $@

cxx-check: $(CXX_DIR)/fns.inc $(CXX_OBJS)
	@for m in "$(M0P_FLAGS)" "$(M3_FLAGS)" "$(M4_FLAGS)" "$(M7_FLAGS)" "$(M33_FLAGS)"; do \
	  for s in $(CXX_STDS); do \
	    $(ARM_CXX) $$m -std=$$s $(CXX_WARN) $(LIB_INC) -I$(CXX_DIR) -fsyntax-only \
	      -x c++ $(CXX_DIR)/headers.h || exit 1; \
	  done; \
	done
	@for s in $(CXX_STDS); do \
	  $(HOST_CXX) -std=$$s $(CXX_WARN) $(LIB_INC) -I$(CXX_DIR) test/cxx/cxx_main.cpp \
	    $(CXX_OBJS) -lm -o $(CXX_DIR)/cxx_main_$$s && $(CXX_DIR)/cxx_main_$$s || exit 1; \
	done
	@for h in $(CXX_HPP); do \
	  echo "#include \"$${h#cxx/include/}\"" | \
	    $(HOST_CXX) -std=c++17 $(CXX_WRAP) -fsyntax-only -x c++ - || exit 1; \
	done
	@for m in "$(M0P_FLAGS)" "$(M3_FLAGS)" "$(M4_FLAGS)" "$(M7_FLAGS)" "$(M33_FLAGS)"; do \
	  for s in c++17 c++20; do \
	    echo '#include "flexlib/flexlib.hpp"' | \
	      $(ARM_CXX) $$m -std=$$s $(CXX_WRAP) -fsyntax-only -x c++ - || exit 1; \
	  done; \
	done
	@echo '#include "flexlib/flexlib.hpp"' | \
	  $(HOST_CXX) -std=c++14 $(CXX_WRAP) -fsyntax-only -x c++ - 2>&1 | \
	  grep -q 'need C++17 or later' || { echo "flexlib.hpp compiled as C++14. Restore the version check in detail/block.hpp."; exit 1; }
	@for t in $(CXX_TEST); do \
	  for s in c++17 c++20; do \
	    $(HOST_CXX) -std=$$s $(CXX_WRAP) test/cxx/$$t.cpp $(CXX_OBJS) -lm \
	      -o $(CXX_DIR)/$${t}_$$s && $(CXX_DIR)/$${t}_$$s || exit 1; \
	  done; \
	done
	@for m in m3:"$(M3_FLAGS)" m33:"$(M33_FLAGS)"; do \
	  f=$${m#*:}; o=$(CXX_DIR)/cost_$${m%%:*}; \
	  $(ARM_CC) $$f $(STD) $(WARN) $(WERROR) -O2 -ffunction-sections $(LIB_INC) \
	    -c test/cxx/cost.c -o $$o.c.o && \
	  $(ARM_CXX) $$f -std=c++17 $(CXX_WRAP) -O2 -ffunction-sections \
	    -c test/cxx/cost.cpp -o $$o.cpp.o || exit 1; \
	  for x in c cpp; do \
	    $(ARM_OBJDUMP) -d --no-show-raw-insn $$o.$$x.o | awk \
	      '/^[0-9a-f]+ <.*>:$$/ { f = $$2; gsub(/[<>:]/, "", f) } \
	       /^ +[0-9a-f]+:\t/ { n[f]++ } END { for (f in n) print f, n[f] }' \
	      > $$o.$$x.txt; \
	  done; \
	  for fn in $(CXX_COST); do \
	    a=$$(awk -v f=$$fn '$$1 == f { print $$2 }' $$o.c.txt); \
	    b=$$(awk -v f=$$fn '$$1 == f { print $$2 }' $$o.cpp.txt); \
	    test -n "$$a" && test "$$a" = "$$b" || \
	      { echo "$$fn on $${m%%:*} takes $$b instructions in C++ and $$a in C. Compare $$o.c.o and $$o.cpp.o."; exit 1; }; \
	  done; \
	done
	@echo "cxx-check: the C headers build as C++11 and C++20. The classes build as C++17 and C++20 and match the C calls' instruction counts."

.PHONY: cxx-check

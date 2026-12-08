# Checks that C++ code can include the public headers and call the libraries.

ARM_CXX  = arm-none-eabi-g++
HOST_CXX ?= g++
CXX_DIR  = $(BUILD)/cxx
CXX_STDS = c++11 c++20
CXX_WARN = $(WARN) -Wpedantic $(WERROR)
CXX_OBJS = $(patsubst %.c,$(CXX_DIR)/c/%.o,$(LIB_SRCS))

$(CXX_DIR)/headers.h: $(DOCS_HEADERS)
	@mkdir -p $(dir $@)
	@printf '#include "%s"\n' $(notdir $(DOCS_HEADERS)) > $@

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

.PHONY: cxx-check

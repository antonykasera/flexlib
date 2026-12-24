STACK_OBJS = $(patsubst %.c,$(BUILD)/stack/$(1)/%.o,$(LIB_SRCS))

define STACK_RULE
$(BUILD)/stack/$(1)/%.o: %.c
	@mkdir -p $$(@D)
	$(ARM_CC) $(2) $(STD) -O2 -ffunction-sections $(LIB_INC) \
		-fcallgraph-info=su -c $$< -o $$@
endef
$(eval $(call STACK_RULE,m3,$(M3_FLAGS)))
$(eval $(call STACK_RULE,m4,$(M4_FLAGS)))

stack: $(call STACK_OBJS,m3) $(call STACK_OBJS,m4)
	$(PYTHON) tools/stack_use.py $(ARM_OBJDUMP) "$$($(ARM_CC) -dumpfullversion)" \
		$^ > docs/results/stack.md

.PHONY: stack

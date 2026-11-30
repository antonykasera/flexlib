# Documentation site: Sphinx and Breathe over the Doxygen XML of docs-check

SITE_DIR := docs/site
SITE_VENV ?= build/site-venv
SITE_PY := $(SITE_VENV)/bin/python
# bin/python links to uv's interpreter. The stamp is a file of its own.
SITE_DONE := $(SITE_VENV)/.installed
SITE_EXAMPLES := $(wildcard $(SITE_DIR)/examples/*.c)

$(SITE_DONE): $(SITE_DIR)/requirements.txt
	uv venv -q --allow-existing $(SITE_VENV)
	VIRTUAL_ENV=$(SITE_VENV) uv pip install -q -r $<
	@touch $@

# The examples build with -Werror and run, and their output must match the
# .out files the pages show. fnn_ examples link the model in examples/model.
site-examples:
	@mkdir -p build/site-examples
	@for f in $(SITE_EXAMPLES); do \
	  b=build/site-examples/$$(basename $$f .c); nn=""; \
	  case $$(basename $$f) in fnn_*) nn="-Inn/include -I$(SITE_DIR)/examples/model \
	    -DFNN_ROUNDING=FNN_ROUND_TFLITE $(SITE_DIR)/examples/model/*.c $(FNN_SRCS)";; esac; \
	  $(HOST_CC) -std=c11 -Wall -Wextra -Wconversion -Wsign-conversion -Werror \
	    -Iarch -Iutils/include -Imath/include -Idsp/include $$f $$nn \
	    $(FU_SRCS) $(FM_SRCS) $(FD_SRCS) -o $$b -lm && $$b > $$b.txt || exit 1; \
	  if [ -f $${f%.c}.out ]; then \
	    diff -u $${f%.c}.out $$b.txt || { echo "$$f: output differs"; exit 1; }; \
	  fi; \
	done
	@echo "Site examples: $(words $(SITE_EXAMPLES)) ok"

site: docs-check site-examples $(SITE_DONE)
	$(SITE_PY) -m sphinx -W --keep-going -q -b html $(SITE_DIR) build/site/html
	@echo "Site: build/site/html/index.html"

.PHONY: site site-examples

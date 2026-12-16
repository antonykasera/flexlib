API_FILE = api/flexlib.api
API_REF ?= $(shell git describe --tags --abbrev=0 --match 'v*' 2>/dev/null)
API_DUMP = $(PYTHON) tools/api_dump.py --cc $(ARM_CC) --xml build/doxygen/xml \
           $(filter %.h,$(DOCS_HEADERS))

api: docs-check
	$(API_DUMP) --out $(API_FILE)

api-check: docs-check
	$(API_DUMP) --check $(API_FILE)
	$(if $(API_REF),$(API_DUMP) --compat $(API_REF))

.PHONY: api api-check

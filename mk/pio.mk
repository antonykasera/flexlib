PIO_VENV ?= $(BUILD)/pio-venv
PIO_DONE := $(PIO_VENV)/.installed
PIO       = PLATFORMIO_CORE_DIR=$(CURDIR)/$(BUILD)/pio-core $(PIO_VENV)/bin/pio
PIO_PKG   = $(CURDIR)/$(BUILD)/pio-pkg/flexlib-$(FLEXLIB_VERSION).tar.gz

$(PIO_DONE):
	uv venv -q --allow-existing $(PIO_VENV)
	VIRTUAL_ENV=$(PIO_VENV) uv pip install -q platformio==6.2.0
	@touch $@

pio-check: $(PIO_DONE)
	@grep -q '"version": "$(FLEXLIB_VERSION)"' library.json || \
	  { echo "library.json: the version is not $(FLEXLIB_VERSION)"; exit 1; }
	rm -rf $(BUILD)/pio-pkg $(BUILD)/pio/libdeps
	mkdir -p $(BUILD)/pio-pkg
	$(PIO) pkg pack -o $(PIO_PKG) .
	FLEXLIB_PIO_PACKAGE=file://$(PIO_PKG) $(PIO) run -d test/pio
	$(BUILD)/pio/build/native/program

.PHONY: pio-check

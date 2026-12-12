ZEPHYR_VERSION ?= v4.5.0
ZEPHYR_WS      ?= $(CURDIR)/$(BUILD)/zephyr/ws
ZEPHYR_VENV    ?= $(CURDIR)/$(BUILD)/zephyr-venv
ZEPHYR_OUT     ?= $(CURDIR)/$(BUILD)/zephyr
ZEPHYR_QEMU    ?= qemu-system-arm
ZEPHYR_WS_DONE := $(ZEPHYR_WS)/.$(ZEPHYR_VERSION)
ZEPHYR_PY_DONE := $(ZEPHYR_VENV)/.installed
ifneq ($(ZEPHYR_SDK),)
ZEPHYR_TC       = ZEPHYR_TOOLCHAIN_VARIANT=zephyr ZEPHYR_SDK_INSTALL_DIR=$(ZEPHYR_SDK)
else
ZEPHYR_TC       = ZEPHYR_TOOLCHAIN_VARIANT=gnuarmemb \
                  GNUARMEMB_TOOLCHAIN_PATH=$$(dirname $$(dirname $$(command -v $(ARM_CC))))
endif
ZEPHYR_ENV      = PATH=$(ZEPHYR_VENV)/bin:$$PATH ZEPHYR_BASE=$(ZEPHYR_WS)/zephyr $(ZEPHYR_TC)

ZEPHYR_BOARDS   = qemu_cortex_m3:lm3s6965evb:cortex-m3 \
                  mps2/an521/cpu0:mps2-an521:cortex-m33 \
                  mps3/corstone300/an547:mps3-an547:cortex-m55
ZEPHYR_EXPECT   = flexlib $(FLEXLIB_VERSION): sin(0.5) 0.4794255, crc32 cbf43926, rms 16384, \
fft 16384, conv -8192, lms 0, resample 8192, requant 2, lowpass 0.5000

$(ZEPHYR_WS_DONE):
	uv venv -q --allow-existing $(ZEPHYR_VENV)
	VIRTUAL_ENV=$(ZEPHYR_VENV) uv pip install -q west
	rm -rf $(ZEPHYR_WS)
	$(ZEPHYR_VENV)/bin/west init -m https://github.com/zephyrproject-rtos/zephyr \
		--mr $(ZEPHYR_VERSION) -o=--depth=1 $(ZEPHYR_WS)
	cd $(ZEPHYR_WS) && $(ZEPHYR_VENV)/bin/west config manifest.project-filter -- '-.*,+cmsis_6'
	cd $(ZEPHYR_WS) && $(ZEPHYR_VENV)/bin/west update --narrow -o=--depth=1
	@touch $@

$(ZEPHYR_PY_DONE): $(ZEPHYR_WS_DONE)
	uv venv -q --allow-existing $(ZEPHYR_VENV)
	VIRTUAL_ENV=$(ZEPHYR_VENV) uv pip install -q -r $(ZEPHYR_WS)/zephyr/scripts/requirements-base.txt
	@touch $@

zephyr-check: $(ZEPHYR_PY_DONE)
	@mkdir -p $(ZEPHYR_OUT)
	@for b in $(ZEPHYR_BOARDS); do \
	  board=$${b%%:*}; m=$${b#*:}; machine=$${m%%:*}; cpu=$${m#*:}; \
	  d=$(ZEPHYR_OUT)/$$(echo $$board | tr / _); rm -rf $$d; \
	  $(ZEPHYR_ENV) cmake -S test/zephyr -B $$d -GNinja -DBOARD=$$board \
	    -DZEPHYR_MODULES=$(ZEPHYR_WS)/modules/hal/cmsis_6 > $$d.log 2>&1 && \
	  $(ZEPHYR_ENV) ninja -C $$d >> $$d.log 2>&1 || { tail -20 $$d.log; exit 1; }; \
	  timeout 20 $(ZEPHYR_QEMU) -machine $$machine -cpu $$cpu -nographic \
	    -serial mon:stdio -kernel $$d/zephyr/zephyr.elf > $$d.run 2>&1; \
	  grep -qF "$(ZEPHYR_EXPECT)" $$d.run || { echo "$$board:"; cat $$d.run; exit 1; }; \
	  echo "$$board: ok"; \
	done

.PHONY: zephyr-check

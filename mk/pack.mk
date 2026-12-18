CMSIS_TOOLBOX_VERSION := 2.16.0
CMSIS_TOOLBOX ?= $(BUILD)/cmsis-toolbox
CMSIS_TOOLBOX_URL = https://artifacts.keil.arm.com/cmsis-toolbox/$(CMSIS_TOOLBOX_VERSION)
CMSIS_TOOLBOX_DONE := $(CMSIS_TOOLBOX)/.installed-$(CMSIS_TOOLBOX_VERSION)
PACK_FILE = $(BUILD)/dist/AntonyKasera.flexlib.$(FLEXLIB_VERSION).pack
PACK_DIR  = $(BUILD)/pack/unpacked
PACK_ENV  = CMSIS_PACK_ROOT=$(CURDIR)/$(BUILD)/pack/root \
            GCC_TOOLCHAIN_$(subst .,_,$(shell arm-none-eabi-gcc -dumpversion))=$(dir $(shell which arm-none-eabi-gcc)) \
            PATH=$(CURDIR)/$(CMSIS_TOOLBOX)/bin:$$PATH

pdsc:
	python3 tools/gen_pdsc.py

pdsc-check:
	python3 tools/gen_pdsc.py --check

pack:
	python3 tools/gen_pdsc.py --pack $(BUILD)/dist

$(CMSIS_TOOLBOX_DONE):
	rm -rf $(CMSIS_TOOLBOX) && mkdir -p $(CMSIS_TOOLBOX)
	cd $(CMSIS_TOOLBOX) && curl -sfLO $(CMSIS_TOOLBOX_URL)/cmsis-toolbox-linux-amd64.tar.gz && \
	  curl -sfLO $(CMSIS_TOOLBOX_URL)/cmsis-toolbox-by-arm-checksums.txt && \
	  grep ' cmsis-toolbox-linux-amd64.tar.gz$$' cmsis-toolbox-by-arm-checksums.txt | sha256sum -c - && \
	  tar -xzf cmsis-toolbox-linux-amd64.tar.gz --strip-components=1
	@touch $@

pack-check: pack $(CMSIS_TOOLBOX_DONE)
	rm -rf $(PACK_DIR) $(BUILD)/pack/out && mkdir -p $(PACK_DIR)
	unzip -q $(PACK_FILE) -d $(PACK_DIR)
	$(PACK_ENV) packchk --pedantic $(PACK_DIR)/AntonyKasera.flexlib.pdsc
	test -f $(BUILD)/pack/root/pack.idx || \
	  $(PACK_ENV) cpackget init https://www.keil.com/pack/index.pidx
	$(PACK_ENV) cbuild test/pack/flexlib.csolution.yml --packs --output $(CURDIR)/$(BUILD)/pack/out
	@for a in $$(find $(BUILD)/pack/out -name 'libflexlib.a'); do \
	  for s in fu_crc32 fm_sqrt_q15 fd_fir_q31 fnn_dense_s8 flexlib_pack_use_cxx; do \
	    arm-none-eabi-nm --defined-only $$a | grep -qw $$s || \
	      { echo "$$a has no $$s, which means a component's sources were not compiled"; exit 1; }; \
	  done; echo "$$a holds a function from each library"; \
	done

.PHONY: pdsc pdsc-check pack pack-check

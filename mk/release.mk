DIST_NAME  = flexlib-$(FLEXLIB_VERSION)
DIST       = $(BUILD)/dist/$(DIST_NAME).tar.gz
DIST_FILES = LICENSE NOTICE README.md CHANGELOG.md api/flexlib.api flexlib.mk flexutils.mk flexmath.mk \
             flexdsp.mk flexnn.mk flexcxx.mk CMakeLists.txt library.json AntonyKasera.flexlib.pdsc \
             zephyr/module.yml zephyr/CMakeLists.txt zephyr/Kconfig \
             $(wildcard arch/*.h internal/*.h utils/*.md utils/include/*.h utils/src/*.[ch] \
                        math/*.md math/include/*.h math/src/*.[ch] \
                        dsp/*.md dsp/include/*.h dsp/src/*.[ch] \
                        nn/*.md nn/include/*.h nn/src/*.[ch] \
                        nn/tools/*.py nn/tools/requirements.txt \
                        cxx/include/flexlib/*.hpp cxx/include/flexlib/*/*.hpp) \
             docs/README.md docs/accuracy.md docs/accuracy-fpu.md docs/testing.md \
             $(wildcard docs/results/*.md)

CONSUMER = $(BUILD)/consumer

deps:
	git submodule update --init --checkout third_party/flex third_party/cmsis-dsp \
		third_party/cmsis-core third_party/cmsis-device-f4 third_party/cmsis-device-h5 \
		third_party/cmsis-nn

dist:
	@grep -q '"version": "$(FLEXLIB_VERSION)"' library.json || \
	  { echo "library.json: the version is not $(FLEXLIB_VERSION)"; exit 1; }
	@mkdir -p $(BUILD)/dist
	tar --sort=name --owner=0 --group=0 --numeric-owner \
		--transform 's,^,flexlib/,' -cf - $(DIST_FILES) | gzip -n > $(DIST)
	cd $(BUILD)/dist && sha256sum $(DIST_NAME).tar.gz > $(DIST_NAME).tar.gz.sha256
	@echo "$(DIST): $(words $(DIST_FILES)) files, $$(du -h $(DIST) | cut -f1)"

consumer: dist
	@test -f third_party/flex/flex.mk || { echo "third_party/flex is missing: make deps"; exit 1; }
	$(MAKE) -s -f test/consumer/check.mk
	rm -rf $(CONSUMER) && mkdir -p $(CONSUMER)/lib
	tar xzf $(DIST) -C $(CONSUMER)/lib
	ln -s $(CURDIR)/third_party/flex $(CONSUMER)/lib/flex
	cp third_party/flex/template/Makefile third_party/flex/template/linker.ld \
		test/consumer/main.c test/consumer/cxx.cpp $(CONSUMER)/
	$(MAKE) -C $(CONSUMER) FLEXLIB_LIBS="dsp nn" FLEXLIB_REQUIRE=$(FLEXLIB_VERSION) \
		EXTRA_CFLAGS=-Werror
	$(MAKE) -s -C $(CONSUMER) FLEXLIB_LIBS=dsp FLEXLIB_REQUIRE=99.0.0 2>&1 | \
		grep -q "older than FLEXLIB_REQUIRE 99.0.0"
	$(MAKE) -s -C $(CONSUMER) FLEXLIB_LIBS=dsp FLEXLIB_REQUIRE=v1.0 2>&1 | \
		grep -q "FLEXLIB_REQUIRE v1.0 is not a version"
	cp -r $(CONSUMER)/lib/flexlib $(CONSUMER)/crlf && sed -i 's/$$/\r/' $(CONSUMER)/crlf/arch/fx_version.h
	test "$$(printf 'include $(CONSUMER)/crlf/flexutils.mk\nall: ; @echo $$(FLEXLIB_VERSION)\n' | \
		$(MAKE) -s --no-print-directory -f -)" = "$(FLEXLIB_VERSION)"
	$(MAKE) -C $(CONSUMER) -f $(CURDIR)/test/consumer/host.mk HOST_CC=$(HOST_CC) \
		HOST_CXX=$(HOST_CXX)

.PHONY: deps dist consumer

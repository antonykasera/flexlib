# The same project built for the host through flexlib.mk, in C and with its C++ part

HOST_CC ?= gcc
HOST_CXX ?= g++
FLEXLIB_LIBS := utils math dsp nn cxx
WARN = -Wall -Wextra -Wconversion -Werror -O2

include lib/flexlib/flexlib.mk

all: build/host/app build/host/app_cxx
	./build/host/app
	./build/host/app_cxx

build/host/app: main.c $(FLEXLIB_SRCS)
	@mkdir -p $(dir $@)
	$(HOST_CC) -std=c11 $(WARN) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		$(FLEXLIB_CFLAGS) $^ -o $@

build/host/cxx.o: cxx.cpp
	@mkdir -p $(dir $@)
	$(HOST_CXX) -std=c++17 $(WARN) $(FLEXLIB_CFLAGS) -c $< -o $@

build/host/app_cxx: main.c build/host/cxx.o $(FLEXLIB_SRCS)
	$(HOST_CC) -std=c11 $(WARN) -ffunction-sections -fdata-sections -Wl,--gc-sections \
		-DCONSUMER_CXX $(FLEXLIB_CFLAGS) $^ -lstdc++ -lm -o $@

.PHONY: all

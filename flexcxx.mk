# flexcxx.mk — the flexlib C++ classes, header-only (pulls in flexdsp.mk).
#
#     include lib/flexlib/flexcxx.mk
#
#     CXXFLAGS += $(FLEXLIB_CFLAGS)   # C++17 or later
#     SRCS     += $(FLEXLIB_SRCS)     # flexdsp, flexmath and flexutils

ifndef FLEXCXX_MK
FLEXCXX_MK := 1

include $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))/flexdsp.mk

FLEXLIB_CFLAGS := $(FLEXLIB_CFLAGS) -I$(FLEXLIB_ROOT)/cxx/include

endif

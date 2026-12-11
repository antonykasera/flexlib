# flexlib.mk
#
#     FLEXLIB_LIBS := utils math dsp nn  # optional: the default set
#     FLEXLIB_LIBS += cxx                # optional: the C++ classes
#     FLEXLIB_REQUIRE := 0.17.0           # optional: stop if lib/flexlib is older
#     include lib/flexlib/flexlib.mk
#
#     CFLAGS += $(FLEXLIB_CFLAGS)
#     SRCS   += $(FLEXLIB_SRCS)

FLEXLIB_LIBS ?= utils math dsp nn

include $(foreach l,$(FLEXLIB_LIBS),\
          $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))/flex$(l).mk)

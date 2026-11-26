# flexutils.mk — flexutils as a library.
#
#     include lib/flexlib/flexutils.mk
#
#     CFLAGS += $(FLEXLIB_CFLAGS)   # include paths; the project's MCU flags apply
#     SRCS   += $(FU_SRCS)          # $(FLEXLIB_SRCS): all flexlib libraries included
#
# Build with -ffunction-sections -fdata-sections and link with --gc-sections.

ifndef FLEXUTILS_MK
FLEXUTILS_MK := 1

FLEXLIB_ROOT := $(patsubst %/,%,$(dir $(lastword $(MAKEFILE_LIST))))

FLEXLIB_VERSION := $(shell awk '/define FLEXLIB_VERSION_(MAJOR|MINOR|PATCH) / \
  { printf "%s%s", s, $$3 + 0; s = "." }' $(FLEXLIB_ROOT)/arch/fx_version.h)
ifneq ($(FLEXLIB_REQUIRE),)
FLEXLIB_REQUIRE_OK := $(shell echo $(FLEXLIB_VERSION) $(FLEXLIB_REQUIRE) | awk '{ \
  if ($$2 !~ /^[0-9]+(\.[0-9]+)?(\.[0-9]+)?$$/) { print "bad"; exit } \
  split($$1, h, "."); split($$2, r, "."); \
  print (h[1] * 10000 + h[2] * 100 + h[3] >= r[1] * 10000 + r[2] * 100 + r[3]) }')
ifeq ($(FLEXLIB_REQUIRE_OK),bad)
$(error FLEXLIB_REQUIRE $(FLEXLIB_REQUIRE) is not a version such as $(FLEXLIB_VERSION))
endif
ifneq ($(FLEXLIB_REQUIRE_OK),1)
$(error flexlib $(FLEXLIB_VERSION) in $(FLEXLIB_ROOT) is older than FLEXLIB_REQUIRE $(FLEXLIB_REQUIRE))
endif
endif

FLEXLIB_CFLAGS := $(FLEXLIB_CFLAGS) -I$(FLEXLIB_ROOT)/arch \
                  -I$(FLEXLIB_ROOT)/utils/include
FU_SRCS := $(wildcard $(FLEXLIB_ROOT)/utils/src/*.c)
FLEXLIB_SRCS := $(FLEXLIB_SRCS) $(FU_SRCS)

endif

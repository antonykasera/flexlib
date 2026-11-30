# Installation

flexlib ships as source. You add it to your project as a directory, usually
`lib/flexlib`, and your build compiles the files it needs next to your own.

## Get the source

Add it as a git submodule and check out a release tag:

```sh
git submodule add https://github.com/antonykasera/flexlib.git lib/flexlib
git -C lib/flexlib checkout v@VERSION@
```

Without git, unpack the release archive instead. Each archive on the
[releases page](https://github.com/antonykasera/flexlib/releases) comes with a SHA-256 checksum.

```sh
tar xf flexlib-@VERSION@.tar.gz -C lib
```

## Make

Include `flexlib.mk` from your Makefile. It defines variables and adds no
rules.

```make
FLEXLIB_LIBS := dsp                # optional; the default is all four
FLEXLIB_REQUIRE := @VERSION@       # optional minimum version
include lib/flexlib/flexlib.mk

CFLAGS += $(FLEXLIB_CFLAGS)        # include paths
SRCS   += $(FLEXLIB_SRCS)
```

`FLEXLIB_LIBS` names the libraries to build. A library pulls in the ones it
depends on. flexdsp and flexnn both need flexmath and flexutils.

`FLEXLIB_REQUIRE` stops the build when the copy in `lib/flexlib` is older
than the version given. A malformed value such as `v1.0` also stops it.

The project template of the [flex](https://github.com/antonykasera/STM32F1-HAL)
HAL reads `FLEXLIB_LIBS` itself. In a flex project, setting that one variable
is enough.

## CMake

Add the directory and link the library you use:

```cmake
set(FLEXLIB_REQUIRE @VERSION@)        # optional minimum version
set(FLEXLIB_DEFINES "FU_CRC_SMALL")  # optional build options
add_subdirectory(lib/flexlib)
target_link_libraries(app PRIVATE flexlib::dsp)
```

The targets are `flexlib::utils`, `flexlib::math`, `flexlib::dsp` and
`flexlib::nn`. Linking one brings its dependencies.

`FLEXLIB_DEFINES` passes [build options](configuration.md) to the libraries
and to the targets that link them. A setting such as `FNN_ROUNDING` then
stays the same in both.

`FetchContent` works with the release archive:

```cmake
include(FetchContent)
FetchContent_Declare(flexlib
  URL https://github.com/antonykasera/flexlib/releases/download/v@VERSION@/flexlib-@VERSION@.tar.gz
  URL_HASH SHA256=...)   # from flexlib-@VERSION@.tar.gz.sha256
FetchContent_MakeAvailable(flexlib)
```

## Unused functions

`FLEXLIB_SRCS` lists all source files of the libraries you name. To keep the
functions you do not call out of the image, compile with
`-ffunction-sections -fdata-sections` and link with `--gc-sections`.

## The flexnn converter

Converting a TFLite model to C needs Python 3.10 or later and a few packages:

```sh
pip install -r lib/flexlib/nn/tools/requirements.txt
```

TensorFlow is not among them. The
[neural networks guide](../guide/neural-networks.md) covers the conversion.

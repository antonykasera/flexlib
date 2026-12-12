# Installation

flexlib ships as source. You add it to your project as a directory, usually
`lib/flexlib`, and your build compiles the files it needs next to your own.

## Get the source

Add it as a git submodule and check out a release tag:

```sh
git submodule add https://github.com/antonykasera/flexlib.git lib/flexlib
git -C lib/flexlib checkout v@VERSION@
```

Without git, unpack the release archive instead. The
[releases page](https://github.com/antonykasera/flexlib/releases) lists a SHA-256 checksum for each archive.

```sh
tar xf flexlib-@VERSION@.tar.gz -C lib
```

## Make

Include `flexlib.mk` from your Makefile. It defines variables and adds no
rules.

```make
FLEXLIB_LIBS := dsp                # optional, all four by default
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

## PlatformIO

flexlib is in the PlatformIO registry. Add it to `lib_deps` and put build
options in `build_flags`, which reach the library's sources too:

```ini
[env:bluepill]
platform = ststm32
board = bluepill_f103c8
framework = cmsis
platform_packages = platformio/toolchain-gccarmnoneeabi@~1.140201.0
lib_deps = antonykasera/flexlib@^@VERSION@
build_flags = -DFU_CRC_SMALL
```

The package builds all four libraries. Keep the `platform_packages` line on
the STM32 platform. Its default toolchain is GCC 7, and flexlib needs GCC 10
or later. With an older one, the build stops at an `#error` in `fx_arch.h`.

## Zephyr

flexlib is a Zephyr module. Add it to your application's `west.yml` and run
`west update`:

```yaml
manifest:
  projects:
    - name: flexlib
      url: https://github.com/antonykasera/flexlib
      revision: v@VERSION@
      path: modules/lib/flexlib
```

Then enable it in `prj.conf`:

```
CONFIG_FLEXLIB=y
```

All four libraries are on by default. The `CONFIG_FLEXLIB_*` options pick the
libraries and set the [build options](configuration.md), such as
`CONFIG_FLEXLIB_FFT_MAX` for `FD_FFT_MAX`.

flexnn's setup functions call `frexp` and `ldexp`, which Zephyr's minimal C
library lacks. flexlib therefore selects a full one, picolibc or newlib.

## CMSIS-Pack

Releases include a CMSIS-Pack, `AntonyKasera.flexlib.@VERSION@.pack`, for tools
that read the Open-CMSIS-Pack format, such as STM32CubeMX and the CMSIS-Toolbox.
The four libraries are its components:

| Component | Needs |
| --- | --- |
| `AntonyKasera::Utility:flexlib:flexutils` | |
| `AntonyKasera::Utility:flexlib:flexmath` | flexutils |
| `AntonyKasera::Utility:flexlib:flexdsp` | flexmath |
| `AntonyKasera::Utility:flexlib:flexnn` | flexmath |

In STM32CubeMX, install the pack file from Software Packs > Manage Software
Packs > From Local. Select the libraries under Software Packs > Select
Components, then enable them in the Middleware and Software Packs panel. CubeMX
copies their files into the generated project's `Utilities/AntonyKasera/` and
adds the include paths.

In a csolution project, point `packs:` at the extracted pack, or at a checkout
of the repository, which has the same layout:

```yaml
packs:
  - pack: AntonyKasera::flexlib
    path: lib/flexlib
```

Then list the components you use, together with the ones they need:

```yaml
components:
  - component: AntonyKasera::Utility:flexlib:flexutils
  - component: AntonyKasera::Utility:flexlib:flexmath
  - component: AntonyKasera::Utility:flexlib:flexdsp
```

Set [build options](configuration.md) as defines in the project, under
`define:`. A project that builds a library rather than an image needs
`build-scope: include` on the components, or their sources stay out of the
library.

## C++ classes

The C++ classes are headers in `cxx/include`, for C++17 or later. Each build
system adds them with one setting:

| Build | Setting |
|---|---|
| Make | `FLEXLIB_LIBS += cxx`, and `$(FLEXLIB_CFLAGS)` in the C++ flags as well |
| CMake | link `flexlib::cxx`, which brings flexdsp, flexmath and flexutils and asks for C++17 |
| PlatformIO | none needed with GCC 14. GCC 10 compiles C++ as C++14 and needs `-std=gnu++17` in its C++ flags |
| Zephyr | `CONFIG_CPP=y` and `CONFIG_STD_CPP17=y`. `CONFIG_FLEXLIB_CXX` then defaults to on |
| CMSIS-Pack | the `AntonyKasera::Utility:flexlib:cxx` component, with C++17 set in the project |

[Using flexlib from C++](../guide/cxx.md) shows them in use.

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

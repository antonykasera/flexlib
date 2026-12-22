# flexlib

[![CI](https://github.com/antonykasera/flexlib/actions/workflows/ci.yml/badge.svg?branch=master)](https://github.com/antonykasera/flexlib/actions/workflows/ci.yml?query=branch%3Amaster)
[![Release](https://img.shields.io/github/v/release/antonykasera/flexlib)](https://github.com/antonykasera/flexlib/releases/latest)
[![License](https://img.shields.io/badge/license-Apache--2.0-blue)](LICENSE)
[![Docs](https://img.shields.io/badge/docs-site-blue)](https://antonykasera.github.io/flexlib/)

C libraries for Cortex-M microcontrollers, covering fixed-point and float math
without an FPU, signal processing, and int8 neural-network inference. Written
in C11 with no external dependencies and no dynamic allocation.

## Libraries

| Library | Prefix | Contents |
| --- | --- | --- |
| [flexutils](utils/README.md) | `fu_` | Bit operations, ring buffers, number formatting and parsing, CRCs, COBS, debouncing, random numbers |
| [flexmath](math/README.md) | `fm_` | Q15, Q31 and Q16.16 arithmetic, float functions on integer instructions, vectors, matrices, quaternions, PID |
| [flexdsp](dsp/README.md) | `fd_` | Filters, FFTs, windows, tone detection, correlation, adaptive filters, resampling, speech features |
| [flexnn](nn/README.md) | `fnn_` | int8 inference with TFLite's arithmetic, and a `.tflite` to C converter |

Error bounds are documented in the public headers. Cycle counts measured on an
STM32F103 (Cortex-M3, 72 MHz) are in [docs/results/f103.md](docs/results/f103.md),
and on an STM32H562 (Cortex-M33 with an FPU, 250 MHz) in
[docs/results/h562.md](docs/results/h562.md).

The [documentation site](https://antonykasera.github.io/flexlib/) has a user
guide, the API reference and the measured cycles and errors.

## Requirements

| Component | Version |
| --- | --- |
| C compiler | C11 (GCC 10 or later on Arm), tested with arm-none-eabi-gcc 10, 13, 14 and 16, host gcc and clang |
| C++ compiler (optional) | C++11 or later to include the headers, C++17 for the classes in `cxx/include`. Tested with arm-none-eabi-g++ 10, 13, 14 and 16, host g++ and clang++ |
| CMake (optional) | 3.16 or later |
| Python (flexnn converter) | 3.10 or later |
| [flex](https://github.com/antonykasera/STM32F1-HAL) (optional) | 1.1.2 or later |

## Installation

Add the repository as a submodule pinned to a release:

```sh
git submodule add https://github.com/antonykasera/flexlib.git lib/flexlib
git -C lib/flexlib checkout v0.20.0
```

Or extract the release archive:

```sh
tar xf flexlib-0.20.0.tar.gz -C lib
```

## Usage

### Make

With the flex project template, list the libraries in `FLEXLIB_LIBS`.
Dependencies are added automatically.

```make
FLEXLIB_LIBS := math
```

In other Make projects, include the fragment. It defines variables and no
rules.

```make
include lib/flexlib/flexlib.mk    # FLEXLIB_LIBS ?= utils math dsp nn
CFLAGS += $(FLEXLIB_CFLAGS)
SRCS   += $(FLEXLIB_SRCS)
```

### CMake

```cmake
set(FLEXLIB_REQUIRE 0.20.0)          # optional minimum version
set(FLEXLIB_DEFINES "FU_CRC_SMALL")  # optional build options
add_subdirectory(lib/flexlib)
target_link_libraries(app PRIVATE flexlib::dsp)
```

The targets are `flexlib::utils`, `flexlib::math`, `flexlib::dsp` and
`flexlib::nn`, and they link their dependencies. `FetchContent` also works with
the release archive:

```cmake
include(FetchContent)
FetchContent_Declare(flexlib
  URL https://github.com/antonykasera/flexlib/releases/download/v0.20.0/flexlib-0.20.0.tar.gz
  URL_HASH SHA256=...)   # from flexlib-0.20.0.tar.gz.sha256
FetchContent_MakeAvailable(flexlib)
```

Compile with `-ffunction-sections -fdata-sections` and link with
`--gc-sections` to remove unused functions.

### PlatformIO

The registry package builds all four libraries. Build options go in
`build_flags`, which also apply to the library. The STM32 platform's default
toolchain is GCC 7. flexlib needs GCC 10 or later, which the
`platform_packages` line selects.

```ini
[env:bluepill]
platform = ststm32
board = bluepill_f103c8
framework = cmsis
platform_packages = platformio/toolchain-gccarmnoneeabi@~1.140201.0
lib_deps = antonykasera/flexlib@^0.20.0
build_flags = -DFU_CRC_SMALL
```

### Zephyr

The repository is a Zephyr module. List it in the application's `west.yml`
and enable it in `prj.conf`. The `CONFIG_FLEXLIB_*` options pick the libraries
and set the build options. flexlib selects a full C library, because flexnn
calls `frexp` and `ldexp`.

```yaml
manifest:
  projects:
    - name: flexlib
      url: https://github.com/antonykasera/flexlib
      revision: v0.20.0
      path: modules/lib/flexlib
```

```
CONFIG_FLEXLIB=y
```

### CMSIS-Pack

Releases include a CMSIS-Pack, `AntonyKasera.flexlib.<version>.pack`, with
each library as a component under `Utility:flexlib` (`flexutils`, `flexmath`,
`flexdsp`, `flexnn`). flexmath needs flexutils, and flexdsp and flexnn need
flexmath.

STM32CubeMX installs the pack from Software Packs > Manage Software Packs and
copies the selected libraries into the generated project. A csolution project
can use the extracted pack, or a checkout of this repository, by path:

```yaml
packs:
  - pack: AntonyKasera::flexlib
    path: lib/flexlib
```

```yaml
components:
  - component: AntonyKasera::Utility:flexlib:flexutils
  - component: AntonyKasera::Utility:flexlib:flexmath
  - component: AntonyKasera::Utility:flexlib:flexdsp
```

In csolution, build options go under `define:`. A library project needs
`build-scope: include` on the components, or their sources stay out of the
build.

### C++

The classes in `cxx/include/flexlib/` hold the state and buffers of the C
types, for C++17 or later. `FLEXLIB_LIBS += cxx` adds them to a Make build,
and `flexlib::cxx` to a CMake one. A call compiles to the C call it wraps, and
`c()` returns the C struct for the C functions.

```cpp
#include "flexlib/dsp.hpp"

static flexlib::dsp::Biquad<fm_q31, 2> lp;

bool lowpass_init() { return lp.butter(FD_LOWPASS, 0.01f) == FD_OK; }
fm_q31 lowpass(fm_q31 x) { return lp.step(x); }
```

### Example

```c
#include <stdio.h>

#include "fm_sqrt.h"
#include "fu_fmt.h"

int main(void) {
  char buf[FU_FMT_Q16_SIZE];
  fm_q16 r = fm_sqrt_q16(2 * FM_Q16_ONE); /* sqrt(2) in Q16.16 */
  fu_fmt_q16(buf, r, 5U);
  puts(buf); /* 1.41422 */
  return 0;
}
```

Saved as `first.c` in the repository root, it builds on a host with:

```sh
cc -std=c11 -Iarch -Iutils/include -Imath/include first.c \
   utils/src/*.c math/src/*.c -o first
```

## Configuration

| Macro | Effect |
| --- | --- |
| `FX_ASSERT_FAIL(file, line)` | Handler for failed argument checks. The default traps. |
| `FX_DISABLE_ASSERT` | Removes argument checks. |
| `FLEXLIB_REQUIRE` | Minimum flexlib version. The build fails on an older tree. |
| `FU_CRC_SMALL` | 16-entry CRC tables instead of 256-entry tables. |
| `FM_LUT_IN_RAM` | Places the flexmath tables (2.8 KB) in `.data`. |
| `FD_FFT_MAX` | Largest FFT length in samples, 1024 by default. 2048 and 4096 add a 4 KB table. |
| `FD_LUT_IN_RAM` | Places the 4 KB table of `FD_FFT_MAX` 2048 or 4096 in `.data`. |
| `FNN_ROUNDING` | flexnn rounding mode. See [nn/README.md](nn/README.md#rounding). |

## Versioning

The libraries are versioned and tagged separately (`flexdsp-v0.11.0`). A
repository release (`v0.20.0`) bundles flexutils 1.0.0-rc.1, flexmath
1.0.0-rc.1, flexdsp 0.11.0 and flexnn 0.11.0. Changes are listed in
[CHANGELOG.md](CHANGELOG.md) and the per-library changelogs.

Before 1.0, minor releases may change the API and patch releases do not. From
its 1.0.0, a library stays source compatible through its 1.x releases. This
covers function, type, macro and header names, documented struct fields, the
C++ classes, the build-system names, and the converter's options and generated
names. [api/flexlib.api](api/flexlib.api) lists them, and CI checks it.

Before 1.0.0, a library ships release candidates (`flexutils-v1.0.0-rc.1`).
CI fails on a change that removes or alters a candidate's names. A bug fix or a
new function makes the next candidate. After two weeks with no code change and
no open bug report, the candidate is tagged 1.0.0 as it stands.

The error bounds in the headers hold across 1.x releases. A minor release may
change outputs within a bound, with a changelog entry. A replaced name is
marked `FX_DEPRECATED` for at least two minor releases before a major release
removes it.

The repository stays at 0.x until all four libraries reach 1.0. A caret on a
0.x version, such as `^0.20.0` in PlatformIO, takes patch releases of that
minor.

Issues are read and pull requests reviewed at the maintainer's pace. Security
fixes are made as time allows. There is no roadmap commitment.

## Testing

```sh
make                       # host tests, Cortex-M0+/M3/M4/M7/M33 builds, lint, asm-audit
make host-test HOST_CC=clang
```

[docs/testing.md](docs/testing.md) lists the test targets and references.
[bench/](https://github.com/antonykasera/flexlib/blob/master/bench/README.md)
contains the benchmark firmware, and [docs/accuracy.md](docs/accuracy.md) the
measured errors.

## License

Apache License 2.0. See [LICENSE](LICENSE). Products that ship flexlib must
include the attribution in [NOTICE](NOTICE) (section 4(d) of the license).
Releases up to v0.4.0 were published under the MIT License and are also
granted under Apache-2.0.

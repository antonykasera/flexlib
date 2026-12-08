# STM32H562

:::{bench-board} h562
:::

The same bench firmware runs on an STM32H562, a Cortex-M33 with the DSP
extension and a single-precision FPU. The integer functions give the same
results as on the STM32F103, and some of their q15 and int8 loops use the
DSP extension. The float functions use the FPU, within the bounds in their
headers.

Board
: STM32H562 (Cortex-M33) at 250 MHz, CPUID {bm}`CPUID`.

Build
: {bm}`build`, with the FPU (`-mfloat-abi=hard`).

Method
: Cycles per call {bm}`cycles per call`. The tables give the minimum, median
  and maximum over the samples. [Measurement](../../design/measurement.md)
  describes the method and what the numbers include.

Golden check
: The output hashes of the flexlib rows match the host build's. For the
  float rows, the host build runs the FPU paths.

## Overhead

These rows time the counter read, which the other rows subtract, and an
empty call.

:::{bench-rows}
CYCCNT read
empty
:::

## Shared layer

Each row times one call of an `fx_arch.h` intrinsic.

:::{bench-rows} fx_arch.h
FX_SSAT
FX_USAT
:::

## Float operations

These rows time a float multiply and a float divide in a call, which the FPU
executes. They give a scale for the float rows on the other pages.

:::{bench-rows}
float multiply
float divide
:::

```{toctree}
:hidden:

utils
math
dsp
nn
```

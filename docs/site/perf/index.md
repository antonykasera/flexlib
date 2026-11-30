# Performance and accuracy

These pages give the cycles a flexlib call takes on a Cortex-M3, and the
largest error of its result.

The cycle counts come from a bench firmware on an STM32F103. It times flexlib
next to its baselines, built with the same compiler and flags in the same
image. The baselines are newlib, libgcc's soft float, CMSIS-DSP and CMSIS-NN.

Board
: STM32F103 (Cortex-M3) at 72 MHz: CPUID {bm}`CPUID`.

Build
: {bm}`build`.

Method
: Cycles per call {bm}`cycles per call`. Each table gives the minimum, median and maximum
  over the samples. [Measurement](../design/measurement.md) describes the
  method and what the numbers include.

Golden check
: The output hash of each flexlib row matches the host build's.

| Page | Contents |
|---|---|
| [flexutils](utils.md) | bits, formatting, parsing, CRCs, rings, COBS, debouncing, random numbers |
| [flexmath](math.md) | fixed point, square roots, division, trigonometry, logarithms, float functions, linear algebra, PID, and their errors |
| [flexdsp](dsp.md) | vectors, filters, windows, tones, noise, FFTs, correlation, LMS, resampling, audio features, and their errors |
| [flexnn](nn.md) | layers, fused layers, sub-byte weights and whole models, next to CMSIS-NN |

## Overhead

The cost of the timing itself, which is subtracted from all other rows, and
an empty call.

:::{bench-rows}
CYCCNT read
empty
:::

## Shared layer

The intrinsics of `fx_arch.h`, the layer under the four libraries, one call
each.

:::{bench-rows} fx_arch.h
FX_SSAT
FX_USAT
:::

## Soft-float operations

Single operations through libgcc, for scale.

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

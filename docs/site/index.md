# flexlib

flexlib is four C11 libraries for Cortex-M microcontrollers. They need no
FPU, allocate no memory and depend on no other library. On cores with the DSP
extension or an FPU, some of their loops use it.

The headers state the error bound of each numeric function. Cycle counts on
an STM32F103 and an STM32H562, measured next to newlib, CMSIS-DSP and
CMSIS-NN, are in [Performance and accuracy](perf/index.md).

| Library | Prefix | Contents |
|---|---|---|
| [flexutils](api/utils/index.md) | `fu_` | bits, formatting, parsing, CRCs, rings, COBS, debouncing, random numbers |
| [flexmath](api/math/index.md) | `fm_` | fixed point, float functions that need no FPU, vectors, matrices, quaternions, PID |
| [flexdsp](api/dsp/index.md) | `fd_` | FIR and biquad filters, windows, tones, noise, FFTs, correlation, LMS, resampling, audio features |
| [flexnn](api/nn/index.md) | `fnn_` | int8 inference from TFLite models, with a converter from `.tflite` to C |

## Where to start

[Installation](getting-started/installation.md) adds flexlib to a Make or
CMake project, and [A first program](getting-started/first-program.md) builds
a short example on your PC.

The [user guide](guide/index.md) starts from tasks such as filtering an ADC
signal or converting a TFLite model.

## Requirements

| Component | Version |
|---|---|
| C compiler | C11 (GCC 10 or later on Arm). Tested with arm-none-eabi-gcc 10, 13, 14 and 16, host gcc and clang |
| C++ compiler (optional) | C++11 or later to include the headers, C++17 for the classes in `cxx/include`. Tested with arm-none-eabi-g++ 10, 13, 14 and 16, host g++ and clang++ |
| CMake (optional) | 3.16 or later |
| Python (flexnn converter) | 3.10 or later |
| [flex](https://github.com/antonykasera/STM32F1-HAL) (optional) | 1.1.2 or later |

## License

flexlib is released under the
[Apache License 2.0](https://github.com/antonykasera/flexlib/blob/master/LICENSE).

```{toctree}
:hidden:

getting-started/index
guide/index
quickref/index
api/index
perf/index
design/index
```

# Configuration

Build options are preprocessor macros. Define them for the whole build, your
own files included. Use `-D` in your compiler flags, or `FLEXLIB_DEFINES` in
CMake.

| Macro | Default | Effect |
|---|---|---|
| `FX_ASSERT_FAIL(file, line)` | `__builtin_trap()` | Called when an argument check fails |
| `FX_DISABLE_ASSERT` | not defined | Compiles the argument checks out |
| `FU_CRC_SMALL` | not defined | 16-entry CRC tables instead of 256-entry ones |
| `FM_LUT_IN_RAM` | not defined | Places the flexmath tables (2.8 KB) in `.data` |
| `FD_FFT_MAX` | `1024` | Largest FFT length in samples. 2048 and 4096 add a 4 KB table |
| `FD_LUT_IN_RAM` | not defined | Places that 4 KB table in `.data` |
| `FNN_ROUNDING` | `FNN_ROUND_UP` | How flexnn rounds a layer's sums to int8 |

## Argument checks

flexlib checks arguments that would otherwise produce wrong results without
an error, such as an output buffer that overlaps an input it must not. A
failed check calls `FX_ASSERT_FAIL(file, line)`.

By default that traps. With a debugger attached, execution stops on the
failed check, which is about as direct as a bug report gets.

To report the failure instead, define the macro for the whole build, or
before the first flexlib header in each file:

```c
#define FX_ASSERT_FAIL(file, line) board_fault((file), (line))
```

The handler must not return. If it does, the call carries on with the bad
argument.

Defining `FX_DISABLE_ASSERT` compiles the checks out.

## Tables in RAM

On a Cortex-M3 at 72 MHz, flash reads take two wait states, and a table
lookup can pay for them. `FM_LUT_IN_RAM` and `FD_LUT_IN_RAM` move the tables
to `.data`, which the startup code copies to RAM.

The lookups then run without wait states, at the price of 2.8 KB of RAM for
flexmath and 4 KB for the large FFT table.

## FFT size

`FD_FFT_MAX` caps the FFT length. Up to the default of 1024, the FFTs take
their twiddle factors from flexmath's sine table.

Lengths of 2048 and 4096 need a 4 KB table of their own. Set `FD_FFT_MAX` to
the largest length you use.

## Rounding in flexnn

`FNN_ROUNDING` picks how flexnn rounds a layer's sums back to int8. The
default, `FNN_ROUND_UP`, rounds once with ties up.

`FNN_ROUND_TFLITE` gives the integers of the TFLite interpreter.
`FNN_ROUND_GEMMLOWP` gives those of CMSIS-NN and TFLite Micro. The
[neural networks guide](../guide/neural-networks.md) covers the modes in
detail.

Give the library and your application the same mode. Otherwise a converted
model does not link.

## DSP extension and FPU

flexlib reads the target from the compiler's flags. There is no macro to
set. With `-mcpu=cortex-m4`, `cortex-m7` or `cortex-m33`,
some q15 and int8 loops use the DSP extension. They give the same results
as on a Cortex-M3.

With an FPU in the flags, such as `-mfpu=fpv5-sp-d16 -mfloat-abi=hard`, the
float functions of flexdsp use it, and so do {c:func}`fm_sqrtf` and
{c:func}`fm_recipf`. They need the FPSCR as it comes out of reset, which
rounds to nearest, keeps subnormals and leaves default NaN off.
[Accuracy and rounding](../guide/accuracy.md#float-on-a-core-with-an-fpu)
covers how the errors change.

# State, buffers and aliasing

A stereo lowpass needs one set of coefficients and two memories, one per
channel. flexlib keeps that split in plain sight. Coefficients come in as
`const` arrays. Each filter keeps its history in a state buffer that you
declare, and the library allocates no memory of its own.

## Two filters, one set of coefficients

This example runs a 5-tap moving average on two channels:

```{literalinclude} ../examples/fd_state.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fd_state.out
:language: text
```

Both `FD_FirQ15` objects point at the same `h`, and each has its own state
buffer, sized with `FD_FIR_STATE_LEN(TAPS, CHUNK)`.

The left channel's third output is 600 because the history starts at zero.
Three of the five taps see 1000 by then, and the other two still see
silence. By sample 39 the channel has settled at 1000. The right channel
alternates between 2000 and -2000, and five such samples average to 400 or
-400.

## Sizing state buffers

A FIR state buffer holds the last `ntaps - 1` inputs plus room for a chunk of
new ones. Longer blocks run in chunk-sized pieces. The example pushes 40
samples through a chunk of 16.

A larger chunk shuffles the history less often and saves cycles, with the
same outputs.

Other headers follow the same pattern, with a macro for each buffer size.
`FD_LMS_STATE_LEN()` sizes an adaptive filter's state, and
`FNN_CONV_SCRATCH()` the scratch space of a convolution layer.

The coefficients and buffers must outlive the objects that use them. Static
arrays, as in the example, meet that.

## Stack

No function allocates arrays that grow with the input. The table lists the
function with the highest stack use in a library. The figures include the
functions it calls.

| Library | Cortex-M3 (bytes) | Cortex-M4 (bytes) | Function |
|---|---|---|---|
| flexutils | {stack}`fu_snprintf @ cortex-m3` | {stack}`fu_snprintf @ cortex-m4` | {c:func}`fu_snprintf` |
| flexmath | {stack}`fm_mat4_mul_f32 @ cortex-m3` | {stack}`fm_mat4_mul_f32 @ cortex-m4` | {c:func}`fm_mat4_mul_f32` |
| flexdsp | {stack}`fd_biquad_quantize_q15 @ cortex-m3` | {stack}`fd_biquad_quantize_q15 @ cortex-m4` | {c:func}`fd_biquad_quantize_q15` |
| flexnn | {stack}`fnn_dwpw_s8 @ cortex-m3` | {stack}`fnn_dwpw_s8 @ cortex-m4` | {c:func}`fnn_dwpw_s8` |

These figures are for GCC 16 at `-O2`. They leave out your interrupt handlers
and callbacks, and the compiler's runtime functions, such as software float and
64-bit division. `docs/results/stack.md` in the repository lists the figures per
function.

## In-place calls

Whether an output may share memory with an input depends on the function.
The element-wise functions of `fd_vec.h` accept `y` equal to an input of the
same type. {c:func}`fnn_dense_s8` requires `y` to differ from `x`, and checks
it.

The reference page of each function states its rule. Where the reference
does not mention it, give the output its own buffer.

## Alignment

Most functions accept arrays at their natural alignment. A few need more. The
real FFTs take 4-byte aligned input, and packed flexnn weights must be 4-byte
aligned. The reference pages state these requirements.

The load and store functions of `fu_bits.h` work through pointers with no
alignment requirement.

## Interrupts and threads

flexlib keeps no hidden global state. Calls on different objects can run at
the same time, from different interrupt handlers or threads. Two calls on the
same object cannot.

The rings of `fu_ring.h` are built for one producer and one consumer on the
same core. A typical pair is an interrupt handler and the main loop.

## Argument checks

A call that breaks a documented rule, such as an overlapping buffer or a size
out of range, trips an argument check.
[Configuration](../getting-started/configuration.md#argument-checks) explains
what happens then.

## See also

| Page | Contents |
|---|---|
| [`fd_fir.h`](../api/dsp/fd_fir.md) | the filter used here |
| [Firmware utilities](utilities.md#receiving-bytes) | a ring between a DMA and the main loop |

# State, buffers and aliasing

Suppose a stereo signal needs the same lowpass on both channels. The
coefficients are the same for both, while each channel has its own history of
past samples.

flexlib keeps that split explicit. Coefficients are passed in as `const`
arrays, and each filter keeps its history in a state buffer that you declare.
The library allocates no memory of its own.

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

Both `FD_FirQ15` objects point at the same array `h`. Each one gets its own
state buffer, sized with `FD_FIR_STATE_LEN(TAPS, CHUNK)`.

The first value, 600, is the left channel's third output. The history starts
at zero, and at that point three of the five taps see 1000.

By sample 39 the left channel has settled at 1000. The right channel
alternates between 2000 and -2000. Five such samples average to 400 or -400,
and sample 39 gives -400.

## Sizing state buffers

A FIR state buffer holds the last `ntaps - 1` inputs, plus room for a chunk of
new ones. Blocks longer than the chunk run in chunk-sized pieces. The example
passes 40 samples through a chunk of 16.

A larger chunk copies the history less often, which saves cycles. The
outputs stay the same.

Other headers follow the same pattern, with a macro for each buffer size.
`FD_LMS_STATE_LEN()` sizes an adaptive filter's state, and
`FNN_CONV_SCRATCH()` the scratch space of a convolution layer.

The coefficients and buffers must outlive the objects that use them. Static
arrays, as in the example, meet that.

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

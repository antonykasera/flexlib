# Using flexlib from C++

The C headers already work from C++. What a C++ project tends to miss is the
bookkeeping. A filter in C is a struct, a coefficient array, a state buffer
sized by a macro and an init call, and none of them may move. The classes in
`cxx/include/flexlib/` keep all of that in one object.

## A lowpass in one object

This is the biquad example from [Filtering](filtering.md), in C++:

```{literalinclude} ../examples/cxx_biquad.cpp
:language: cpp
```

It prints:

```{literalinclude} ../examples/cxx_biquad.out
:language: text
```

`Biquad<fm_q31, 2>` holds the coefficients and history of two sections.
`butter()` designs and loads a 4th-order Butterworth, and after 1000 samples
the output sits 541 LSB short of the step, the number the C version prints.
Same code underneath, same result.

`c()` hands back the C struct, and the `fd_biquad_*` functions work on it.
The reset in the example is a plain C call on the C++ object.

## The rules

The classes need C++17. They allocate no memory and use no exceptions or
RTTI, and a call compiles to the same code as the C call it wraps. The test
suite compares the instruction counts on a Cortex-M3 and a Cortex-M33.

An object that holds its buffers cannot be copied or moved, because the C
struct inside points at them. A filter that keeps a pointer to its
coefficients, such as `Fir<fm_q31, 32>`, takes a named array. A temporary
array does not compile.

Set-up that can fail returns the C status, `FD_Status`, and the compiler
warns when the result is ignored.

## The classes

| Namespace | Classes |
|---|---|
| `flexlib::dsp` | `Fir`, `FirDecim`, `FirInterp`, `Biquad`, `Resample`, `HalfbandDecim`, `HalfbandInterp`, `Cic`, `DcBlock`, `OnePole`, `MovAvg`, `Lms`, `Goertzel`, `Nco`, `Osc`, `Mel`, `Dct`, `CfftF32`, `RfftF32` |
| `flexlib::math` | `PidQ16`, `PidF32` |
| `flexlib::utils` | `Ring`, `Queue`, `CobsRx` |

Block members take a pointer and a count, a raw array, a `std::array` or,
under C++20, a `std::span`. With arrays the compiler checks that the output
has room, including for decimators and resamplers. Scalar functions such as
`fm_sqrt_q15` stay in C.

`fnn_tflite.py --cxx` writes a class for a converted model, covered in
[Neural networks](neural-networks.md#c-classes).

[Installation](../getting-started/installation.md#c-classes) lists the
setting for each build system.

## See also

| Page | Contents |
|---|---|
| [Filtering](filtering.md) | the C version of the example |
| [State, buffers and aliasing](state.md) | what the classes keep for you |

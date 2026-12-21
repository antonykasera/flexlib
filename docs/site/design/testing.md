# Testing

A function that rounds one input in a million the wrong way will sail
through a test on a thousand random inputs. Where the input space allows,
flexlib's tests try all of it. Elsewhere they compare against references
that cannot share the library's mistakes.
[docs/testing.md](https://github.com/antonykasera/flexlib/blob/master/docs/testing.md)
lists the make targets.

## All inputs

The scalar functions of flexmath and the text functions of flexutils are
checked on all inputs wherever there are at most $2^32$ of them. That covers
functions of one 32-bit argument, and those of two 16-bit arguments.

`make exhaustive` runs these checks. `make exhaustive-slow` adds text
formatting against the C library and the float block conversions.

## References

Where there are too many inputs to try, the tests compare each result with a
reference computed another way. A reference built from the library's own
code would repeat its bugs.

| Modules | Reference |
| --- | --- |
| `fm_linalg`, `fm_quat`, `fm_pid` | exact 128-bit or `long double` sums |
| `fd_` fixed point | 128-bit integer models of the same arithmetic, for identical results |
| `fd_` float | `__float128` references |
| `fd_window`, `fd_tone`, `fd_noise` | `long double`, and noise statistics |
| `fnn_` | 64-bit models of the TFLite, gemmlowp and CMSIS-NN arithmetic, in all rounding modes |

## Module by module

| Module | Host tests |
|---|---|
| `fu_bits` | Bit counts at 0, all ones and single bits. Loads and stores at address offsets 0 to 7. {c:func}`fu_sext` on all 12-bit values and 100000 random widths |
| `fu_cobs` | Published example frames, random frames in place and out of place, malformed input, and the receiver on frames cut short |
| `fu_crc` | Published check values for `123456789`, and 4000 random buffers at offsets 0 to 7 against a bitwise reference, with and without `FU_CRC_SMALL` |
| `fu_debounce` | Reference counters on inputs that bounce after each change, and glitches shorter than the sample count |
| `fu_fmt` | All $2^32$ inputs of the integer and Q16.16 formats, all $2^32$ floats against glibc's `%.*f` at 0 to 9 digits, and {c:func}`fu_snprintf` at all buffer sizes |
| `fu_parse` | All 32-bit values printed and read back, Q16.16 against an exact decimal reference with its midpoints, and the edge cases |
| `fu_rand` | Known-answer sequences from the reference code, and chi-square tests of the bounded draws |
| `fu_ring` | Random sequences of operations against an array model, and a simulated circular DMA with wraps and a full ring |
| `fm_fixed` | Q15 arithmetic on all $2^32$ pairs, conversions on all $2^32$ float bit patterns, and Q31 and Q16.16 against 128-bit integers |
| `fm_sqrt` | {c:func}`fm_isqrt32` on all $2^32$ inputs, the Q31 and Q16.16 roots on all positive inputs, and {c:func}`fm_isqrt64` on $10^6$ squares and their neighbours |
| `fm_div` | {c:func}`fm_div_q15` on all $2^32$ pairs, {c:func}`fm_recip_q16` on all $2^32$ inputs, and the q31 and Q16.16 forms on $2^32$ hashed pairs |
| `fm_trig` | Q15 on all 65536 angles and the Q31 sine on all $2^32$, with the cosine and pair functions identical to the sine |
| `fm_atan` | {c:func}`fm_atan2_q15` on all $2^32$ pairs, the Q31 asin and acos on all $2^32$ inputs, and {c:func}`fm_atan2_q31` on $2^32$ hashed pairs |
| `fm_exp` | The logarithms on all positive inputs, the exponentials on all $2^32$, and {c:func}`fm_pow_q16` on $2^32$ hashed pairs |
| `fm_float` | All $2^32$ floats against `double`, atan2 on hashed pairs, and the special values, signed zeros and subnormals |
| `fm_linalg` | q31 identical to 128-bit sums on 300000 cases each, and float against exact sums with cancellation, overflow and special values |
| `fm_pid` | Identical to a 128-bit model on 40000 random controllers, and an RC plant that settles at the setpoint |
| `fm_quat` | 200000 cases each against `long double`, aliasing and special values, and the norm of q within $2^-22$ of 1 after $10^5$ steps |
| `fd_vec` | Q15 arithmetic and magnitudes on all $2^32$ pairs, the other functions identical to 128-bit references with guard bytes, and float sums against `__float128` |
| `fd_fir` | Identical to a 128-bit convolution at 16 lengths and 6 chunk sizes, in place and one sample at a time. The same for decimators and interpolators. The float form within its bound on 7 kinds of signal |
| `fd_biquad` | Identical to a 128-bit cascade, with error feedback, split blocks and resets. Designs against the RBJ cookbook formulas in `double`. The float form identical to `__float128` sections rounded once |
| `fd_filt` | Identical to 128-bit references at 40 coefficients and windows of 1 to 300, one-pole corners at -3.01 dB, and medians against sorting |
| `fd_window` | Fixed windows at all lengths up to 4096 against `long double`, parametric windows at 3 parameters and 7 lengths, and gains against exact sums |
| `fd_tone` | Goertzel state identical to a 32-bit model, NCO outputs identical to {c:func}`fm_sin_q31`, and the oscillator's amplitude and phase over $10^6$ samples |
| `fd_noise` | Gaussian mean, variance, kurtosis and tails over 200000 samples, uniform chi-square over all 65536 values, and triangular range and variance |
| `fd_fft` | All sizes from 2 to 4096 identical to an integer model of each stage, the double DFT at 16 to 1024 points, and the float forms from $2^-130$ to $2^120$ |
| `fd_corr` | Identical to 128-bit sums at all sizes to 12 x 12 and pairs up to 300 x 300, Levinson against a 128-bit model, and the float forms within their bound |
| `fd_lms` | Identical to a 128-bit model at 6 lengths in the three forms, with resets and step changes, and identification of a 5-tap system |
| `fd_resample` | Identical to interpolation then decimation for l and m up to 8, half-bands against the full filter, and CIC against 128-bit moving sums at all orders |

## Compilers and targets

The host tests run under AddressSanitizer and UndefinedBehaviorSanitizer,
with GCC and with clang. The libraries also build with warnings as errors
for the Cortex-M0+, M3, M4, M7 and M33.

The host tests then run again with `FX_EMULATE_DSP` and `FX_EMULATE_FPU`.
The first runs the DSP-extension paths on the PC in plain C. The second runs
the FPU paths in the host's float arithmetic. The DSP-extension paths must
give the same results as the Cortex-M3 code.

`make cxx-check` compiles the public headers as C++11 and C++20 for the same
cores. A C++ program then takes the address of all functions they declare
and links against the C build. A header without C linkage fails that link.
The C++ classes build as C++17 and C++20, and their calls compile to the same
instruction counts as the C calls.

`make contract-check` builds the M7 and M33 code again with
`-ffp-contract=fast`, the default in GNU C modes, and fails when the code
changes. A fused multiply-add rounds once where the source rounds twice, and
your filter's coefficients would then depend on a build flag.

`make asm-audit` reads the compiled Cortex-M code and checks it against a
list. The list caps a function's instruction count and names instructions it
must contain. A stray call to a libgcc helper, such as soft float or
division, fails unless the list allows it.

## On the board

The bench firmware runs the cases on an STM32F103 and an STM32H562 and
hashes their outputs. The host computes the same hashes, and the two must
match. [Measurement](measurement.md) describes how the cycles are counted.

## Neural networks

`make nn-check` runs flexnn and its converter against the TFLite
interpreter's reference kernels. It covers single layers, whole models
written without TensorFlow, and models exported by TensorFlow itself.

`make nn-cmsis` compiles CMSIS-NN for the host and compares it with flexnn
in `FNN_ROUND_GEMMLOWP`, layer by layer. The outputs must be identical, not
close.

The converter's [`--check` option](../guide/neural-networks.md) runs the same
comparison on your own model. You do not have to take these pages' word for
it.

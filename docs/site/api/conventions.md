# API conventions

The four libraries share their naming, argument order, state handling and
error handling. The reference pages list the declarations. This page gives
the rules they follow.

## Names

| Item | Rule | Example |
|---|---|---|
| Functions | the library prefix, then the format | `fd_fir_q15`, `fm_sqrt_q31`, `fnn_dense_s8` |
| Formats | `_q15`, `_q31`, `_q16` for Q16.16, `_f32`, and `_s8` in flexnn | `fm_div_q16` |
| Float functions with a C library twin | the C library name with the `fm_` prefix | `fm_sqrtf`, `fm_atan2f` |
| flexnn conversions | the TFLite verb, then the source and target formats | `fnn_quantize_f32_s8` |
| Types | the prefix in capitals, then the name and format | `FD_FirQ15`, `FU_Ring`, `FM_PidQ16` |
| Macros | the prefix in capitals | `FD_FIR_STATE_LEN`, `FNN_LAYOUT_VERSION` |
| The shared layer | `fx_` and `FX_` | `fx_clz`, `FX_ASSERT` |
| C++ classes | a namespace per library, with the format as a template parameter or, where the C type cannot tell, in the name | `flexlib::dsp::Fir<fm_q15, 32>`, `flexlib::math::PidQ16` |

`fm_q31` and `fm_q16` are the same C type, `int32_t`. The function name
carries the format.

## Arguments

| Library | Order | Example | Counts |
|---|---|---|---|
| flexutils | destination, then source | `fu_cobs_encode(dst, src, n)` | bytes, in `size_t` |
| flexmath, flexdsp, flexnn | state or descriptor, input, output, count | `fd_fir_q15(f, x, y, n)` | samples, in `uint32_t` |

Set-up functions in flexdsp take the state, then the coefficients, their count
and the settings, and last the history buffer and its length
(`fd_resample_init_q15(r, h, ntaps, l, m, state, state_len)`). Design and
window functions take the output array first, then its length and the settings
(`fd_fir_design(h, ntaps, band, f1, f2, win)`).

The header says where an output may be the input ("y may be x"). Elsewhere
input and output must not overlap. [State, buffers and
aliasing](../guide/state.md) shows both cases.

## State

`*_init_*` takes the coefficients and the buffers the state uses, which must
outlive it, and starts from zero history. `*_reset_*` clears the history and
keeps the coefficients. The processing functions take the state first.

## Errors

A programmer error, such as a zero length or a shift out of range, fails an
`FX_ASSERT`, which traps. Define `FX_ASSERT_FAIL` to report it instead, or
`FX_DISABLE_ASSERT` to compile the checks out.

A failure that depends on run-time data returns a status. The values are
fixed.

| Type | Success | Failures |
|---|---|---|
| `FD_Status` | `FD_OK` = 0 | `FD_ERR_UNSTABLE` = 2, `FD_ERR_RANGE` = 3 |
| `FNN_Status` | `FNN_OK` = 0 | `FNN_ERR_SHAPE` = 1, `FNN_ERR_RANGE` = 2, `FNN_ERR_QUANT` = 3 |
| `FU_ParseStatus` | `FU_PARSE_OK` = 0 | `FU_PARSE_SYNTAX` = 1, `FU_PARSE_RANGE` = 2 |

## Structs

| Kind | Types | Rule |
|---|---|---|
| Opaque | filter, ring and controller states such as `FD_FirQ15`, `FU_Ring`, `FM_PidQ16` | set up through the init functions. Their fields can change in a later release. |
| Value types | `fd_cq15`, `fd_cq31`, `fd_cf32`, `FM_Quat`, `FD_BiquadDesign`, `FD_Nco`, `FNN_Shape`, `FNN_Quant`, `FNN_Out` | fields fixed. Initializers in field order work. |
| Layer descriptors | `FNN_Dense`, `FNN_Conv`, `FNN_DwConv`, `FNN_Pool`, `FNN_Mean`, `FNN_Add` | a later release can add fields. Fill them with designated initializers, which leave new fields at zero. |
| Documented fields of opaque structs | `FU_CobsRx.errors`, `FU_Debounce.state`, `FU_Debounce32.state` | readable. The other fields are opaque. |

## What is public

The public API is the documented declarations in `arch/` and in the
libraries' `include/` directories, the C++ classes in `cxx/include/flexlib/`,
the build-system names and the converter's options and generated names.
Headers in `src/` and `internal/`, private struct fields and undocumented
declarations are not part of it.

The repository lists the public API in
[`api/flexlib.api`](https://github.com/antonykasera/flexlib/blob/master/api/flexlib.api),
and CI checks it against the headers. [Versions](../getting-started/versions.md)
says what a release keeps compatible.

# Changelog

Repository releases. Per library: [utils/CHANGELOG.md](utils/CHANGELOG.md),
[math/CHANGELOG.md](math/CHANGELOG.md), [dsp/CHANGELOG.md](dsp/CHANGELOG.md),
[nn/CHANGELOG.md](nn/CHANGELOG.md).

## v0.22.0 (2026-12-24)

flexdsp 0.13.0.

- flexdsp: `fd_biquad_quantize_q15` and `fd_biquad_quantize_q31` return the new status `FD_ERR_GAIN` when rounding distorts a section. The q15 and q31 one-pole smoother and DC blocker settle to the exact final value, which changes their outputs ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- `make stack` writes the stack use of the public functions to `docs/results/stack.md`.

## v0.21.0 (2026-12-23)

flexdsp 0.12.0 and flexnn 0.12.0.

- flexdsp: the half-band decimator and interpolator have separate types, and `fd_lms_init_*` takes the step size and mode before the history buffer. Code that uses either must be updated ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexnn: models converted by this release no longer link with a library built in another `FNN_ROUNDING` mode ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- Zephyr: `CONFIG_FLEXLIB_FFT_LUT_IN_RAM` now needs `CONFIG_FLEXLIB_FFT_MAX` above 1024. Up to 1024 there is no separate FFT table to move, and Zephyr warns if the option is set.

## v0.20.0 (2026-12-22)

flexutils 1.0.0-rc.1 and flexmath 1.0.0-rc.1.

- CI fails on a change that removes or alters a flexutils or flexmath name in `api/flexlib.api`. 1.0.0 keeps those names ([README](README.md#versioning)).
- `api/flexlib.api` ships in the release archive, the PlatformIO package and the CMSIS-Pack.

## v0.19.0 (2026-12-17)

flexdsp 0.11.0 and flexnn 0.11.0.

- arch: `fx_arch.h` no longer defines `FX_ALIGN_LINE`, `FX_COLD`, `FX_OPAQUE`, `FX_PRAGMA`, `FX_UNROLL`, `FX_RESTRICT`, `FX_DSP_PATH` and `FX_FPU_PATH`, which served the libraries' own sources. A project that used one of them must define it itself.
- arch: `fx_version.h` no longer defines `FX_STR` and `FX_STR_`. `FLEXLIB_VERSION` is the same string as before.
- arch: `FX_DEPRECATED(msg)` marks a declaration as deprecated. Code that uses the declaration gets a compiler warning that includes `msg`.
- flexmath: `fm_core.h` and `fm_sum.h` moved from `math/include/` to `internal/`, which is not on the include path. They were not documented and are not part of the API.
- flexdsp: the `fd_fir_decim`, `fd_fir_interp`, `fd_dcblock`, `fd_movavg` and `fd_onepole` filters have reset functions ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexnn: generated C fills the layer descriptors by field name. Models must be converted again ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- C++: `FirDecim`, `FirInterp`, `DcBlock` and `OnePole` have `reset()`.
- C++: `flexlib::math::Pid<T>` is replaced by `PidQ16` and `PidF32`. `Pid<fm_q31>` compiled and meant Q16.16, because `fm_q31` and `fm_q16` are one type.
- [api/flexlib.api](api/flexlib.api) lists the public API, and CI checks it against the tree.

## v0.18.0 (2026-12-12)

flexdsp 0.10.1 and flexnn 0.10.0.

- flexlib is a CMSIS-Pack, described by `AntonyKasera.flexlib.pdsc`, with each library as a component under `Utility:flexlib`.
- C++ classes in `cxx/include/flexlib/` hold the state and buffers of the stateful flexdsp, flexmath and flexutils types and call their C functions. They need C++17.
- The PlatformIO package, the Zephyr module (`CONFIG_FLEXLIB_CXX`) and the CMSIS-Pack (component `cxx`) include the C++ classes.
- On a Cortex-M33, flexdsp's `fd_fir_q31` with 32 taps takes 7% fewer cycles, with the same results ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexnn's `fnn_tflite.py --cxx` also writes C++ classes for a converted model ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.17.0 (2026-12-09)

flexdsp 0.10.0 and flexnn 0.9.0.

- flexdsp: `fd_shift_q15` and `fd_q31_to_q15` work on pairs of values on cores with the DSP extension. The q15 and q31 RMS, variance and standard deviation take fewer cycles on all cores, with the same results ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexnn: `fnn_tflite.py --mcpu` chooses the weight layout for the target CPU. `fnn_conv_s8` runs layers such as 3 x 3 with 8 input channels two pixels at a time on cores with the DSP extension ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.16.0 (2026-12-09)

flexnn 0.8.0.

- flexnn: `fnn_dense_s8` and `fnn_conv_s8` with weights in rows take 10 to 24% fewer cycles on a Cortex-M33, with the same outputs ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.15.0 (2026-12-08)

flexdsp 0.9.0.

- flexlib is a Zephyr module, with Kconfig options for the libraries and the build options.
- flexlib is a PlatformIO package, described by `library.json`.
- Builds with GCC older than 10 on Arm stop at an `#error`. They failed at link, because the older `arm_acle.h` lacks `__ssat` and the DSP intrinsics.
- flexdsp: the design functions give the same coefficients under `-ffp-contract=fast`. `FD_ERR_GAIN` is removed ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).

## v0.14.1 (2026-12-08)

flexutils 0.1.4, flexmath 0.2.7, flexdsp 0.8.1 and flexnn 0.7.1.

- The public headers declare C linkage and compile as C++11 or later. C++ code that called flexlib failed to link.
- arch: `FX_STATIC_ASSERT`, `_Static_assert` in C and `static_assert` in C++.

## v0.14.0 (2026-12-08)

flexdsp 0.8.0 and flexnn 0.7.0.

- flexdsp: the q15 element-wise operations, sums, complex products, FIR, biquad, convolution and correlation use the DSP extension on cores that have it, with the same results ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexnn: `fnn_dwconv_s8` runs 3 x 3 filters with SMLABB and SMLATT on cores with the DSP extension, with the same outputs ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- arch: `fx_smlsld`, `fx_smlaldx`, `fx_smladx`, `fx_smusd`, `fx_smuadx`, `fx_smlabb` and `fx_smlatt`, single instructions with the DSP extension and plain C with the same results elsewhere.

## v0.13.0 (2026-12-05)

flexmath 0.2.6, flexdsp 0.7.0 and flexnn 0.6.0.

- flexdsp: the float sums, FIR, biquad, FFTs, convolution and correlation use the FPU on cores that have one, within the bounds in their headers ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexmath: `fm_sqrtf` and `fm_recipf` use VSQRT and VDIV on cores with an FPU, with the same results ([math/CHANGELOG.md](math/CHANGELOG.md)).
- flexnn: weights in rows run with SMLAD on cores with the DSP extension, and `fnn_tflite.py --rows` writes them ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- arch: `fx_sxtb16_ror8`, SXTB16 of bytes 1 and 3, a single instruction with the DSP extension and plain C with the same results elsewhere.
- arch: `fx_sqrtf`, a square root rounded once (VSQRT), on targets with an FPU.

## v0.12.0 (2026-11-30)

flexnn 0.5.0 and flexutils 0.1.3.

- flexnn: C from `fnn_tflite.py` checks `FNN_LAYOUT_VERSION` 2 when it compiles, and models converted by earlier releases must be converted again. `fnn_dense_s8`, `fnn_softmax_s8` and the conversions assert their arguments ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- flexutils: `fu_ring.c` compiles without warnings when `FX_DISABLE_ASSERT` is defined ([utils/CHANGELOG.md](utils/CHANGELOG.md)).
- `FLEXLIB_REQUIRE` stops the Make and CMake builds when its value is not a version such as 0.11.1. Values such as `v1.0` passed the check.
- `flexutils.mk` reads `fx_version.h` with CRLF line endings, which put carriage returns in `FLEXLIB_VERSION`.

## v0.11.1 (2026-11-26)

flexnn 0.4.1.

- flexnn: softmax in `FNN_ROUND_GEMMLOWP` and `FNN_ROUND_TFLITE` builds uses TFLite's fixed-point arithmetic and matches the TFLite interpreter and CMSIS-NN ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.11.0 (2026-11-25)

flexnn 0.4.0.

- flexnn: convolution weights in 4 bits or ternary, with the same outputs as int8 and 14 to 26% fewer cycles than packed int8. The converter writes them when a model's weights fit ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.10.1 (2026-11-24)

flexnn 0.3.1.

- flexnn: packed fully connected and convolution layers gave wrong outputs in builds with link-time optimisation. Builds without it compile to the same code as before ([nn/CHANGELOG.md](nn/CHANGELOG.md)).

## v0.10.0 (2026-11-23)

flexnn 0.3.0, flexdsp 0.6.0.

- flexnn: a depthwise layer and its 1 x 1 convolution, and a convolution and its max pool, run as one pass, and `fnn_tflite.py` fuses them when that shrinks the arena. 1-D layers run one input column at a time (`fnn_stream.h`), and `fnn_tflite.py --stream` writes a step function for a whole model. `fnn_dwconv_s8` is 6-14% faster ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- flexdsp: mel bands, their logs and the DCT-II for speech features, all integer (`fd_mfcc.h`, [dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- Bench: the keyword-spotting model R3 converted, the fused pairs, R2 streamed and MFCC frames against CMSIS-DSP's.

## v0.9.0 (2026-11-23)

flexnn 0.2.0.

- flexnn: `fnn_tflite.py` converts a full-integer int8 `.tflite` model to C, with a memory plan that writes layers in place where it can, packed weights, and `--check` against the TFLite interpreter. `FNN_ROUND_TFLITE` gives the interpreter's integers for a whole model. Pools can write over their input ([nn/CHANGELOG.md](nn/CHANGELOG.md)).
- Tests: nn-check converts reference models, TensorFlow's own exports and random graphs, and runs them against the interpreter.
- Bench: an eleventh image, `nn2`, with two converted models against CMSIS-NN.

## v0.8.0 (2026-11-22)

flexnn 0.1.0.

- flexnn (`fnn_`), a new library: int8 inference with TFLite's arithmetic. Fully connected, convolution, depthwise, pooling, mean, add and concatenation layers, activation tables, softmax, argmax, and conversions in and out of int8, in three rounding modes, one of them matching the outputs of TFLite Micro and CMSIS-NN ([nn/CHANGELOG.md](nn/CHANGELOG.md)). `flexnn.mk`, the `flexlib::nn` CMake target, and `nn` in the default `FLEXLIB_LIBS`.
- Tests: `make nn-check` runs flexnn against the TFLite interpreter, and `make nn-cmsis` against CMSIS-NN built for the host. CMSIS-NN 8.0.0 is a new submodule.
- Bench: a tenth image, `nn`, with CMSIS-NN baselines and three whole models.

## v0.7.0 (2026-11-21)

flexdsp 0.5.0.

- CMake: `flexlib::utils`, `flexlib::math` and `flexlib::dsp` targets through `add_subdirectory`, with `FLEXLIB_REQUIRE` and `FLEXLIB_DEFINES`. The release archive includes `CMakeLists.txt`.
- flexdsp: float convolution and correlation ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).

## v0.6.0 (2026-11-21)

flexdsp 0.4.0 and flexmath 0.2.5.

- flexdsp: LMS reset and step-size setter ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexdsp: float FIR and biquad filters, FFTs, sums and element-wise operations ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- arch: `fx_fmaf`, a fused multiply-add (VFMA), on targets with an FPU.
- Bench: the report can go over SWD with SEGGER RTT (`BENCH_REPORT=rtt`), for boards without USB.
- Bench: an STM32F405 port (`BENCH_TARGET=f405`); CMSIS 6 and ST's F4 device headers are new submodules for it.
- Bench: a ninth image, `dsp6`, with the CMSIS-DSP f32 functions in soft float and flexdsp's internal float block conversions.

## v0.5.0 (2026-11-12)

flexdsp 0.3.0, flexmath 0.2.4 and flexutils 0.1.2.

- License: Apache-2.0, with a NOTICE file for products that ship flexlib. Earlier releases (MIT) are granted under Apache-2.0 too.
- flexdsp: faster q31 FFTs and real inverse FFTs ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- Bench: rows for the FFT kernels the board had not run (odd sizes, quiet input, q31 inverses).
- flexdsp: convolution, correlation, autocorrelation, Levinson-Durbin and LMS adaptive filters ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- Bench: a seventh image, `dsp4`, for them.
- flexdsp: sample-rate conversion: rational l / m, half-band by 2, CIC decimation ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- Bench: an eighth image, `dsp5`, for it.

## v0.4.0 (2026-11-11)

flexdsp 0.2.0 and flexmath 0.2.3.

- flexdsp: complex and real FFTs in q15 / q31 with block floating point ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- flexmath: `fm_core.h`, an internal header for flexdsp ([math/CHANGELOG.md](math/CHANGELOG.md)).
- Bench: a sixth image, `dsp3`, for the transforms; its shared scratch is 8 KB.

## v0.3.1 (2026-11-11)

flexdsp 0.1.1.

- flexdsp: faster biquad sections for audio EQ ([dsp/CHANGELOG.md](dsp/CHANGELOG.md)).
- Bench: flex 1.2.0.

## v0.3.0 (2026-11-11)

flexdsp 0.1.0 (first release), flexmath 0.2.2 and flexutils 0.1.1.

- flexdsp (`dsp/`, `flexdsp.mk`, prefix `fd_`): the library's folder, fragment and shared types; `FLEXLIB_LIBS` includes it by default. Modules: `fd_vec.h`, `fd_fir.h`, `fd_biquad.h`, `fd_filt.h`, `fd_window.h`, `fd_tone.h`, `fd_noise.h`.
- flex's template compiles flexdsp from v1.1.2; utils and math work with v1.1.0 and later.
- Bench: the flexdsp cases in two images, `dsp` and `dsp2`.
- `fx_arch.h`: packed halfword-pair wrappers (`fx_smlad`, `fx_smlald`, `fx_smuad`, `fx_smusdx`, `fx_qadd16`, `fx_qsub16`, `fx_shadd16`, `fx_sxtb16`, `FX_SSAT16`, `fx_pkhbt`, `fx_pkhtb`, `fx_smmulr`, `fx_smulwb`, `fx_smlawb`): single instructions on Cortex-M4/M7, plain C with the same results elsewhere.
- `fx_arch.h`: `FX_HAVE_FPU`, `FX_DSP_PATH` (`FX_EMULATE_DSP` runs the DSP-extension paths on the C versions), `FX_RESTRICT`, `FX_LIKELY` / `FX_UNLIKELY`, `FX_ALIGN`, `FX_UNROLL`.

## v0.2.0 (2026-11-10)

flexutils 0.1.1 and flexmath 0.2.1, and the first release archive.

- The libraries have their own `include/` and `src/`, and use `$(FLEXLIB_CFLAGS)` for include paths.
- `flexlib.mk`: all libraries named in `FLEXLIB_LIBS` in one include.
- The fragments can be included in arbitrary order and more than once.
- Release archive (`make dist`): the libraries, fragments and docs, about 70 KB.
- `fx_version.h` (`FLEXLIB_VERSION`, `FLEXLIB_VERSION_NUM`); the fragments set `FLEXLIB_VERSION`, and `FLEXLIB_REQUIRE` stops the build on an older copy.
- GCC 13: `fx_clz`, `fx_ctz` and `fx_rev16` compile to single instructions with no zero checks; the float functions are 5-23 instructions shorter.
- flex and CMSIS-DSP are fetched by `make deps`; `git submodule update --recursive` in a project skips them.
- Bench moved to `bench/core`, `bench/cases`, `bench/port/f103`; results in `docs/results/`; flex and CMSIS-DSP under `third_party/`.

## v0.1.0 (2026-11-09)

First release: flexutils 0.1.0 and flexmath 0.2.0, with F103 bench results and the CMSIS-DSP accuracy comparison.

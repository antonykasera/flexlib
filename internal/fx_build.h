/**
 * @file fx_build.h
 * @brief Macros shared by the flexlib sources and tests, not part of the API
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FX_BUILD_H
#define FX_BUILD_H

#include "fx_arch.h"

/* FX_EMULATE_DSP runs the DSP-extension paths on the C versions. */
#if FX_HAVE_DSP || defined(FX_EMULATE_DSP)
#define FX_DSP_PATH 1
#else
#define FX_DSP_PATH 0
#endif

/* FX_EMULATE_FPU runs the FPU paths in the host's float arithmetic. */
#if FX_HAVE_FPU || defined(FX_EMULATE_FPU)
#define FX_FPU_PATH 1
#else
#define FX_FPU_PATH 0
#endif

/* 32 bytes is an M7 cache line. Tables of 64 bytes or more use it. */
#define FX_ALIGN_LINE __attribute__((aligned(32)))

#define FX_COLD __attribute__((cold, noinline))

/* The empty asm hides x's value from the optimiser. */
#define FX_OPAQUE(x) __asm__("" : "+r"(x))

#define FX_PRAGMA(x) _Pragma(#x)
#define FX_UNROLL(n) FX_PRAGMA(GCC unroll n)

#endif /* FX_BUILD_H */

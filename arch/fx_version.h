/**
 * @file fx_version.h
 * @brief flexlib release version; the .mk fragments read it from here
 *
 * Copyright (c) 2026 Antony Kasera
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef FX_VERSION_H
#define FX_VERSION_H

/** Major version. */
#define FLEXLIB_VERSION_MAJOR 0
/** Minor version. */
#define FLEXLIB_VERSION_MINOR 19
/** Patch version. */
#define FLEXLIB_VERSION_PATCH 0

/** The version as one number */
#define FLEXLIB_VERSION_NUM                                                    \
  (FLEXLIB_VERSION_MAJOR * 10000 + FLEXLIB_VERSION_MINOR * 100 +               \
   FLEXLIB_VERSION_PATCH)

/** The version as a string, "MAJOR.MINOR.PATCH". */
#define FLEXLIB_VERSION "0.19.0"

#endif /* FX_VERSION_H */

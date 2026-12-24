# Versions

The four libraries are versioned separately. A release of one gets a tag with
its name, such as `flexdsp-vX.Y.Z`.

A repository release bundles a version of all four libraries. It carries a plain
tag, `v@VERSION@` for this one, and it is the version to pin in a submodule
or to download as an archive.

## Compatibility

From its 1.0.0 on, such as `flexutils-v1.0.0`, a library stays source
compatible. A project that builds against one 1.x release builds against the
later 1.x releases without edits. Before 1.0, a minor release can change an
API and a patch release does not.

| Covered | Not covered |
|---|---|
| function names, parameter lists and their meaning | struct sizes and private fields, which a rebuild picks up |
| type names, documented struct fields, enum names and values | `internal/` and undocumented declarations |
| public macros and build options | cycle counts |
| header names and the C++ classes | the hashes the test suite compares outputs with |
| CMake targets, Make variables, Zephyr `CONFIG_FLEXLIB_*` symbols, CMSIS-Pack component IDs and the PlatformIO package name | |
| `fnn_tflite.py`'s options and the names it writes. C converted by a 1.x release builds with the later 1.x releases. | |

The repository release stays at 0.x until all four libraries reach 1.0. Its
release notes name the libraries that are past 1.0. On PlatformIO and other
tools that read versions as semver, a caret on a 0.x version such as
`^0.22.0` takes the 0.22 patch releases and stops before 0.23.0.

[API conventions](../api/conventions.md) has the struct rules and the list of
what is public.

## Release candidates

A library reaches 1.0.0 through release candidates, tagged
`flexutils-v1.0.0-rc.1`, `flexutils-v1.0.0-rc.2` and so on. A candidate ships
in a repository release alongside the other libraries.

The candidate's API is the 1.0.0 API. CI compares changes with
`api/flexlib.api` and fails when a function, type or macro of the library
disappears or changes. A bug fix or a new function still gets in, as the next
candidate. When a candidate has gone two weeks with no code change and no open
bug report, it is tagged 1.0.0 as it stands.

## Results

The error bound in a function's header holds across 1.x releases. A minor
release can change outputs within the bound, and its changelog says so. With `FNN_ROUND_TFLITE`,
flexnn's outputs keep matching the TFLite interpreter, and with
`FNN_ROUND_GEMMLOWP` they keep matching CMSIS-NN.

## Deprecation

A name that a 1.x release replaces stays, marked with `FX_DEPRECATED`. The
compiler warns where it is used and names the replacement. The old name keeps
working for at least two minor releases of its library and goes in the next
major release.

## Support

Issues are read and pull requests reviewed at the maintainer's pace. Security
fixes are made as time allows. There is no roadmap commitment.

## The version in code

`fx_version.h` gives the version to C code. `FLEXLIB_VERSION_NUM` is
$10000 major + 100 minor + patch$, and a static assertion checks a minimum at
compile time:

```c
#include "fx_version.h"

_Static_assert(FLEXLIB_VERSION_NUM >= 1100, "flexlib 0.11.0 or later");
```

## Models converted by an older release

C written by `fnn_tflite.py` checks `FNN_LAYOUT_VERSION`. When a release
raises it, the old C refuses to build and asks for the model to be converted
again.

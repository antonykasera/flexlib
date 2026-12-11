# Versions

The four libraries are versioned separately. A release of one gets a tag with
its name, such as `flexdsp-vX.Y.Z`.

A repository release bundles one version of each library. It carries a plain
tag, `v@VERSION@` for this one, and it is the version to pin in a submodule
or to download as an archive.

## Compatibility

Before 1.0, a minor release can change an API. A patch release does not.

Read the [changelog](https://github.com/antonykasera/flexlib/blob/master/CHANGELOG.md) before moving to a new
minor version. Each library also has a changelog of its own, for
[flexutils](https://github.com/antonykasera/flexlib/blob/master/utils/CHANGELOG.md),
[flexmath](https://github.com/antonykasera/flexlib/blob/master/math/CHANGELOG.md),
[flexdsp](https://github.com/antonykasera/flexlib/blob/master/dsp/CHANGELOG.md) and
[flexnn](https://github.com/antonykasera/flexlib/blob/master/nn/CHANGELOG.md).

## The version in code

`fx_version.h` gives the version to C code. `FLEXLIB_VERSION_NUM` is
$10000 major + 100 minor + patch$, and a static assertion checks a minimum at
compile time:

```c
#include "fx_version.h"

_Static_assert(FLEXLIB_VERSION_NUM >= 1100, "flexlib 0.11.0 or later");
```

## Models converted by an older release

C written by `fnn_tflite.py` records the data layout it was written for. When
a release changes that layout, the old C refuses to build and asks for the
model to be converted again.

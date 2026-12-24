# flexlib docs

- [results/f103.md](results/f103.md): the bench cases on the STM32F103, with
  baselines. `make bench-run` writes it, and
  [bench/README.md](https://github.com/antonykasera/flexlib/blob/master/bench/README.md)
  describes the method.
- [results/stack.md](results/stack.md): the stack use of the public functions on
  the Cortex-M3 and M4. Written by `make stack`.
- [accuracy.md](accuracy.md): flexmath's and flexdsp's errors next to
  CMSIS-DSP's. Written by `make accuracy`.
- [testing.md](testing.md): the build and test commands, and the references
  the modules are tested against.
- Per library: [flexutils](../utils/README.md), [flexmath](../math/README.md),
  [flexdsp](../dsp/README.md), [flexnn](../nn/README.md).

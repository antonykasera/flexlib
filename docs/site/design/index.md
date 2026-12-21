# Design notes

| Page | Contents |
|---|---|
| [Exact sums](exact-sums.md) | accumulator width, rounding and saturation of sums of products |
| [Block floating point](block-floating-point.md) | stage scaling in the FFTs, the exponent they return, and the float forms |
| [Measurement](measurement.md) | how the cycle counts and errors are measured |
| [The converter's memory plan](converter.md) | how `fnn_tflite.py` places tensors in the arena and checks the plan |
| [Testing](testing.md) | checks over all inputs, references, compilers and the comparisons for flexnn |

```{toctree}
:hidden:

exact-sums
block-floating-point
measurement
converter
testing
```

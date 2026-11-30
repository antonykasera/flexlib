# flexnn

Cycle counts for the flexnn layers and for whole converted models. CMSIS-NN
8.0.0 runs the same layers in the same firmware as the baseline. The board,
build and method are on the [overview](index.md).

## Requantisation

[`fnn_quant.h`](../api/nn/fnn_quant.md)

:::{bench-rows} fnn_quant.h
fnn_requant_s8
arm_nn_requantize
:::

## Fully connected

[`fnn_dense.h`](../api/nn/fnn_dense.md)

:::{bench-rows} fnn_dense.h
arm_fully_connected_s8
:::

## Convolution

[`fnn_conv.h`](../api/nn/fnn_conv.md)

:::{bench-rows} fnn_conv.h
arm_convolve_
!int4
!ternary
! then
:::

## Depthwise convolution

[`fnn_dwconv.h`](../api/nn/fnn_dwconv.md)

:::{bench-rows} fnn_dwconv.h
arm_depthwise_conv_s8
! then
:::

## Fused layers

[`fnn_fused.h`](../api/nn/fnn_fused.md). Each fused pair is listed with the
same two layers run separately.

:::{bench-rows} fnn_fused.h
fnn_dwconv_s8 then
fnn_conv_s8 then
:::

## Sub-byte weights

The convolution cases above with 4-bit and ternary weights.

:::{bench-rows}
fnn_conv_s8, 1 x 1, 64 -> 64, 5 x 5, int4
fnn_conv_s8, 1 x 1, 64 -> 64, 5 x 5, ternary
fnn_conv_s8, 3 x 3, 8 -> 16, 12 x 12, int4
fnn_conv_s8, 3 x 3, 8 -> 16, 12 x 12, ternary
fnn_conv_s8, 5 taps, 16 -> 32, 64, int4
fnn_conv_s8, 5 taps, 16 -> 32, 64, ternary
:::

## Pooling and mean

[`fnn_pool.h`](../api/nn/fnn_pool.md)

:::{bench-rows} fnn_pool.h
arm_max_pool_s8
arm_avgpool_s8
:::

## Add and concatenation

[`fnn_elem.h`](../api/nn/fnn_elem.md), [`fnn_shape.h`](../api/nn/fnn_shape.md)

:::{bench-rows} fnn_elem.h
fnn_concat_s8
arm_elementwise_add_s8
arm_concatenation_s8
:::

## Activation tables

[`fnn_lut.h`](../api/nn/fnn_lut.md)

:::{bench-rows} fnn_lut.h
:::

## Softmax and argmax

[`fnn_softmax.h`](../api/nn/fnn_softmax.md)

:::{bench-rows} fnn_softmax.h
arm_softmax_s8
:::

## Conversions

[`fnn_convert.h`](../api/nn/fnn_convert.md)

:::{bench-rows} fnn_convert.h
:::

## Whole models

Models converted by `fnn_tflite.py`, and the same models built from CMSIS-NN
layers by hand.

:::{bench-rows}
model R
CMSIS-NN layers, model
:::

## Accuracy

flexnn has no error table, because its outputs are checked for equality with
reference implementations. In `FNN_ROUND_TFLITE` they match the TFLite
interpreter's reference kernels, and in `FNN_ROUND_GEMMLOWP` they match
CMSIS-NN. [Testing](../design/testing.md) describes both comparisons.

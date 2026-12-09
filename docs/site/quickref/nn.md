# flexnn

| Task | Function |
|---|---|
| Convert a `.tflite` model to C | `nn/tools/fnn_tflite.py` |
| Choose the weight layout for the target CPU | `fnn_tflite.py --mcpu cortex-m33` |
| Run a fully connected layer | {c:func}`fnn_dense_s8` |
| Pack weights for a core without the DSP extension | {c:func}`fnn_dense_pack_s8` |
| Fold the input zero point into the bias | {c:func}`fnn_fold_bias_s8` |
| Run a convolution | {c:func}`fnn_conv_s8` |
| Pack 4-bit or ternary weights | {c:func}`fnn_conv_pack_s4`, {c:func}`fnn_conv_pack_s2` |
| Run a depthwise convolution | {c:func}`fnn_dwconv_s8` |
| Run a depthwise and 1 x 1 pair in one pass | {c:func}`fnn_dwpw_s8` |
| Run a convolution and max pool in one pass | {c:func}`fnn_convpool_s8` |
| Check a layer's shapes before running it | {c:func}`fnn_conv_check`, {c:func}`fnn_dwconv_check` |
| Max or average pool | {c:func}`fnn_maxpool_s8`, {c:func}`fnn_avgpool_s8` |
| Mean over height and width | {c:func}`fnn_mean_s8` |
| Add two tensors | {c:func}`fnn_add_s8` |
| Join tensors along an axis | {c:func}`fnn_concat_s8` |
| Apply tanh, logistic or another activation | {c:func}`fnn_lut_s8_build`, {c:func}`fnn_lut_s8` |
| Turn scores into probabilities | {c:func}`fnn_softmax_s8` |
| Pick the class | {c:func}`fnn_argmax_s8` |
| Quantise sensor input | {c:func}`fnn_quantize_q15_s8`, {c:func}`fnn_quantize_f32_s8` |
| Dequantise the output | {c:func}`fnn_dequantize_s8_f32` |
| Multiplier for a scale | {c:func}`fnn_quant_from_scale` |
| Run a 1-D layer as samples arrive | {c:func}`fnn_stream_conv1d_s8` |

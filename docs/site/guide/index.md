# User guide

| Page | Contents |
|---|---|
| [Fixed-point numbers](fixed-point.md) | Q15, Q31 and Q16.16, and arithmetic on them in integer instructions |
| [Accuracy and rounding](accuracy.md) | error bounds in LSB and ULP, and the rounding rules |
| [State, buffers and aliasing](state.md) | coefficients, state buffers, in-place calls and alignment |
| [Math functions](math-functions.md) | roots, division, angles, logarithms, vectors, quaternions and PID |
| [Filtering](filtering.md) | FIR and biquad lowpass filters, and small filters for spikes and drift |
| [Spectral analysis](spectral.md) | windows, FFT spectra and the detection of one tone |
| [Correlation, adaptive filters and resampling](correlation.md) | delays, learning an unknown system, and sample-rate changes |
| [Audio features](audio-features.md) | MFCC frames for a keyword spotter |
| [Neural networks](neural-networks.md) | converting a TFLite model to C and running it |
| [Firmware utilities](utilities.md) | rings, packet framing, CRCs, text, buttons, random numbers and byte order |
| [Using flexlib from C++](cxx.md) | classes that hold their state and buffers, with the C API underneath |

```{toctree}
:hidden:

fixed-point
accuracy
state
math-functions
filtering
spectral
correlation
audio-features
neural-networks
utilities
cxx
```

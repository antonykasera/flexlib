# flexdsp

| Task | Function |
|---|---|
| Add, multiply or scale blocks | {c:func}`fd_add_q15`, {c:func}`fd_mul_q15`, {c:func}`fd_scale_q15` |
| Convert a block between formats | {c:func}`fd_q15_to_q31`, {c:func}`fd_q15_to_f32` |
| RMS, mean or variance of a block | {c:func}`fd_rms_q15`, {c:func}`fd_mean_q15`, {c:func}`fd_var_q15` |
| Peak magnitude of a block | {c:func}`fd_absmax_q15` |
| Spare headroom of a block | {c:func}`fd_headroom_q15` |
| Lowpass with a linear phase | {c:func}`fd_fir_design`, {c:func}`fd_fir_q15` |
| Lowpass with few coefficients | {c:func}`fd_biquad_butter`, {c:func}`fd_biquad_q31` |
| Peak, shelf or notch filter | {c:func}`fd_biquad_design` |
| Remove a DC offset | {c:func}`fd_dcblock_q15` |
| Smooth a slow signal | {c:func}`fd_onepole_q15` |
| Remove spikes | {c:func}`fd_median5` |
| Window a block | {c:func}`fd_window_q15` |
| Spectrum of a real signal | {c:func}`fd_rfft_q15`, {c:func}`fd_fft_db_q15` |
| Detect one tone | {c:func}`fd_goertzel_q15` |
| Generate a sine wave | {c:func}`fd_nco_q15` |
| Generate noise or dither | {c:func}`fd_noise_gauss_q15`, {c:func}`fd_noise_tpdf_q15` |
| Delay between two signals | {c:func}`fd_corr_q15`, {c:func}`fd_peak_q15` |
| Convolve two blocks | {c:func}`fd_conv_q15` |
| Identify an unknown system | {c:func}`fd_lms_q15` |
| Change the sample rate by l / m | {c:func}`fd_resample_q15` |
| Decimate by 2 | {c:func}`fd_halfband_decim_q15` |
| Decimate by a large factor | {c:func}`fd_cic_decim_q31` |
| MFCC features of a frame | {c:func}`fd_mel_q15`, {c:func}`fd_log_q16`, {c:func}`fd_dct2_q31` |

# flexutils changelog

## 0.1.4 (2026-12-08)

- The headers declare C linkage when compiled as C++.

## 0.1.3 (2026-11-30)

- `fu_ring.c` compiles without warnings when `FX_DISABLE_ASSERT` is defined. Builds with `-Werror` failed on an unused helper.

## 0.1.2 (2026-11-12)

- Licensed under Apache-2.0 (was MIT; earlier releases are granted under Apache-2.0 too). No code change.

## 0.1.1 (2026-11-10)

- Public headers moved to `utils/include/`. No API change.

## 0.1.0 (2026-11-09)

First release: `fu_bits`, `fu_fmt`, `fu_parse`, `fu_crc`, `fu_ring`, `fu_cobs`, `fu_debounce`, `fu_rand`.

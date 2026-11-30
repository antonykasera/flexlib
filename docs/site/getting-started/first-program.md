# A first program

This program computes the square root of 2 in Q16.16, a 32-bit format with
16 bits after the binary point. It prints the result to five decimals, with
one function from flexmath and one from flexutils.

```{literalinclude} ../examples/flexlib.c
:language: c
```

Save it as `first.c` in the flexlib directory, then build and run it on your
PC:

```sh
cc -std=c11 -Iarch -Iutils/include -Imath/include first.c \
   utils/src/*.c math/src/*.c -o first
./first
```

It prints:

```{literalinclude} ../examples/flexlib.out
:language: text
```

{c:func}`fm_sqrt_q16` rounds the root to the nearest multiple of $2^-16$.
The result is 92682, which stands for 92682 / 65536 = 1.4142150...

{c:func}`fu_fmt_q16` turns that value into text without `printf`. Its output
matches `printf("%.5f", r / 65536.0)`, and the last line of the program
returns 0 when it does.

## On a Cortex-M target

The same source builds for a microcontroller. There, `puts()` needs somewhere
to send its text, such as a UART or a USB serial port.

[Installation](installation.md) shows the build files for Make and CMake. The
program itself does not change.

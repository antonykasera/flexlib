# A first program

The classic first program prints "hello, world". A maths library can do
better with a square root, short and with an answer you already know. This
one computes √2 in Q16.16, a 32-bit format with 16 bits after the binary
point, and prints it to five decimals.

```{literalinclude} ../examples/flexlib.c
:language: c
```

Save it as `first.c` in the flexlib directory and build it on your PC. No
board to wire up yet, and no linker script to argue with.

```sh
cc -std=c11 -Iarch -Iutils/include -Imath/include first.c \
   utils/src/*.c math/src/*.c -o first
./first
```

It prints:

```{literalinclude} ../examples/flexlib.out
:language: text
```

## Where the digits come from

{c:func}`fm_sqrt_q16` returns 92682, the root rounded to the nearest
$2^-16$. Q16.16 reads it as 92682 / 65536 = 1.4142150..., much like a price
kept in cents.

√2 itself rounds to 1.41421, and sharp eyes will catch the 2 at the end. The
program prints the Q16.16 value, which rounds up. Its steps are about
0.000015 wide, and the fifth decimal is where they run out.

{c:func}`fu_fmt_q16` writes the text without `printf`, with the same digits
as `printf("%.5f", r / 65536.0)`. The program returns 0 when the text is
`"1.41422"`, which a build script can check.

## On a Cortex-M target

The same source builds for a microcontroller. There, `puts()` needs a UART
or a USB serial port to talk to. Without one, the answer sits in a buffer,
correct and unheard.

[Installation](installation.md) shows the build files for Make and CMake.

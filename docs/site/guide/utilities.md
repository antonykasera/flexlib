# Firmware utilities

A board that sends readings to a PC over a UART also has to listen. Commands
arrive by DMA while the main loop is busy, and each one has to be fished out
of the byte stream and checked before the board acts on it.

A ring from `fu_ring.h` takes the bytes from the DMA. `fu_cobs.h` finds
where each packet ends, and `fu_crc.h` checks its contents.

## Receiving bytes

A circular DMA writes incoming bytes into its own buffer and keeps going. The
main loop reads them later, at its own pace.

A ring buffer from `fu_ring.h` connects the two. One side moves new bytes into
the ring, and the other reads them out. This example sets up the DMA's state
by hand, with 5 bytes written into a 16-byte buffer:

```{literalinclude} ../examples/fu_ring.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_ring.out
:language: text
```

The count register of an STM32 DMA channel counts down. It reads 11 here,
which means 16 - 11 = 5 bytes have arrived. {c:func}`fu_ring_from_dma` copies
them into the ring and moves `pos` to 5, where the next call starts.

The main loop then takes `hello` out with {c:func}`fu_ring_read`, and the
ring is empty again.

The ring connects one producer and one consumer on the same core, and either
side may be an interrupt handler. Its size must be a power of two. Call
{c:func}`fu_ring_from_dma` often enough that the DMA cannot lap `pos`. A lap
goes unnoticed, and the bytes it overwrote are lost.

## Framing packets

A UART carries bytes with no packet boundaries. COBS encoding removes the
zero bytes from a packet, which leaves the value 0 free to mark where a packet
ends.

The example encodes three bytes, then decodes them one byte at a time, in the
order a receiver would see them:

```{literalinclude} ../examples/fu_cobs.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_cobs.out
:language: text
```

{c:func}`fu_cobs_encode` turns `11 00 22` into `02 11 02 22`. Each code byte
gives the distance to the next zero of the original packet. The example then
appends a 0 to close the frame.

The receiver calls {c:func}`fu_cobs_rx_byte` once per byte. At the 0 it
returns true, with the packet in `buf` and its length in `len`.

The encoding grows a packet by one byte per 254 bytes of data, plus one.
`FU_COBS_MAX(n)` gives the largest encoded size of n bytes.

## Checking packets

A CRC catches bytes that changed on the way. `fu_crc.h` has CRC-8 in the SMBus
and Maxim variants, CRC-16 in the CCITT and Modbus variants, and the CRC-32
of zlib.

The example seals a Modbus RTU request and checks it. It then computes a
CRC-32 over a message that arrives in two parts:

```{literalinclude} ../examples/fu_crc.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_crc.out
:language: text
```

The Modbus CRC of `01 03 00 00 00 0A` is 0xCDC5. Modbus sends it low byte
first, as `C5 CD`. A receiver runs the same CRC over the frame with its CRC
attached, and an intact frame gives 0.

The first argument of each function is the running CRC. Start with the
matching `_INIT` value, then pass each result into the next call. The two
parts `12345` and `6789` give `CBF43926`, the published check value of CRC-32
for `123456789`.

`FU_CRC_SMALL` replaces the 256-entry tables with 16-entry ones. That saves
flash and costs cycles per byte. [Configuration](../getting-started/configuration.md)
lists the build options.

## Text in and out

Readings often leave the board as text. {c:func}`fu_snprintf` handles the
conversions firmware uses, plus `%q` for Q16.16 values, without the C
library's `printf`. This line formats a temperature, an id and a count:

```{literalinclude} ../examples/fu_fmt.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_fmt.out
:language: text
```

The temperature 1546650 in Q16.16 stands for 23.600006... `%.1q` prints it
with one decimal. {c:func}`fu_fmt_q16` writes the same value with four
decimals into a buffer of `FU_FMT_Q16_SIZE` bytes.

{c:func}`fu_snprintf` has no `%f`. Your compiler accepts it without a warning,
and the argument check stops the program when the line runs. Write the float
to a buffer with {c:func}`fu_fmt_f32` and print it with `%s`. The other
conversions it does not support fail the same check.

Commands from the PC arrive as text as well. The functions in `fu_parse.h`
read a number from a string of known length. They need no NUL and skip no
spaces. This example parses a value followed by its unit, then a number too
large for its type:

```{literalinclude} ../examples/fu_parse.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_parse.out
:language: text
```

When `used` is given, the number may be a prefix of the text. `12.5V` gives
12.5 in Q16.16, which is 819200, and `used` reports the 4 characters it took.
The `V` is left for the caller.

When `used` is `NULL`, the whole string must be the number. `4294967296` is
one more than a `uint32_t` holds. The status is `FU_PARSE_RANGE`, printed as
2, and the result saturates to 4294967295.

## Buttons and switches

A mechanical switch bounces for a few milliseconds when it moves.
{c:func}`fu_debounce32` debounces 32 inputs at once, one per bit, from one
sample per tick. A bit changes state after 4 samples in a row disagree with
it. In this example, key 0 bounces once before it settles:

```{literalinclude} ../examples/fu_debounce.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_debounce.out
:language: text
```

Key 0 bounces at tick 1. The four steady samples from tick 2 to tick 5 then
change its state, and the press shows up at tick 5.

{c:func}`fu_debounce32` returns the bits that changed in that call. Masked
with `keys.state`, they give the keys that went down. A single input with its
own sample count uses {c:func}`fu_debounce` instead.

## Random numbers

`fu_rand.h` has two small generators, xorshift32 and xoshiro128\*\*. Neither
is suitable for cryptography. This example rolls a die from one stream and
starts a second stream that does not overlap the first:

```{literalinclude} ../examples/fu_rand.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_rand.out
:language: text
```

{c:func}`fu_xoshiro128_seed` expands the seed 42 through splitmix64, which
makes all seeds usable, 0 included.

`b` starts as a copy of `a`, and {c:func}`fu_xoshiro128_jump` moves it 2^64
steps ahead. Streams made this way do not overlap.

{c:func}`fu_xoshiro128_below` draws from 0 to 5 without the bias of a plain
modulo. Adding 1 gives the die roll, 3 here.

## Bits and byte order

Packets from other devices often carry big-endian fields of odd widths.
`fu_bits.h` loads and stores 16- and 32-bit values in either byte order,
through pointers with no alignment requirement. It also sign-extends narrow
fields. This example decodes a 4-byte frame and encodes a 32-bit value:

```{literalinclude} ../examples/fu_bits.c
:language: c
:start-at: "#include"
```

It prints:

```{literalinclude} ../examples/fu_bits.out
:language: text
```

{c:func}`fu_load_be16` reads the id as 0x1234. The reading sits in the low 12
bits of the next two bytes, 0xF9C, and {c:func}`fu_sext` extends its sign to
give -100.

{c:func}`fu_store_le32` writes 0xDEADBEEF low byte first, which puts `EF` in
`out[0]`. {c:func}`fu_popcount` counts 8 set bits in 0xF0F0.

## See also

| Page | Contents |
|---|---|
| [`fu_ring.h`](../api/utils/fu_ring.md) | rings and queues |
| [`fu_cobs.h`](../api/utils/fu_cobs.md) | COBS framing |
| [`fu_crc.h`](../api/utils/fu_crc.md) | CRCs |
| [`fu_fmt.h`](../api/utils/fu_fmt.md) | number formatting |
| [`fu_parse.h`](../api/utils/fu_parse.md) | number parsing |
| [`fu_debounce.h`](../api/utils/fu_debounce.md) | debouncing |
| [`fu_rand.h`](../api/utils/fu_rand.md) | random numbers |
| [`fu_bits.h`](../api/utils/fu_bits.md) | bit operations and byte order |
| [flexutils performance](../perf/utils.md) | cycle counts |

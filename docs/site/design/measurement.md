# Measurement

The performance pages give two kinds of numbers: the cycles a function
takes, and the distance of its results from the exact answer. Cycles are
measured on the board, and errors on the host.

Both go into generated files, and the pages read their numbers from them.
`make bench-run` writes `docs/results/f103.md`, and `make accuracy` writes
`docs/accuracy.md`. The method below shows how the numbers apply to your own
code.

## Counting cycles

A cycle is one clock period of the core, about 13.9 ns at 72 MHz. The
Cortex-M3 has a free-running 32-bit counter in its debug unit,
`DWT->CYCCNT`, that counts them. The bench firmware runs on an STM32F103 at
72 MHz, with 2 flash wait states and the prefetch buffer on, and measures
each case like this:

1. The case runs once without timing, which loads its code and tables into
   the flash cache.
2. Interrupts are disabled.
3. The function is called once for each of 256 inputs. The inputs come from
   a generator with a fixed seed, and each run times the same work.
4. Each call is timed by reading the counter before and after it, and the
   cost of the two reads is subtracted.
5. The minimum, median and maximum are recorded. The median is the middle of
   the sorted times, and one slow sample does not move it.

The firmware is built with `-O2` and newlib-nano, without link-time
optimisation. A library function is timed as a real call, the kind
your code makes. Rows marked "(inline)" time the function inlined into the
timing loop.

Compiler barriers keep the input after the first counter read and the
result before the second. `make bench-windows` lists the instructions
between the two reads for each case. A window that holds an instruction
reads one cycle high. The `empty, int16 arg` row times a single
one-cycle instruction, and reads {cy}`empty, int16 arg`.

Each case also hashes its outputs, and the firmware compares the hash with
the same code run on the host (`make golden`). The code being timed
therefore computes the same results as the code the tests check, not a
version the compiler optimised away.

A call can move by up to 2 cycles between two builds of the firmware,
because the code lands at different addresses.

### Baselines

CMSIS-DSP is built from source with the same compiler flags, and its block
functions with `ARM_MATH_LOOPUNROLL`. On the Cortex-M3 it runs its generic C
code. newlib's libm and libgcc are the toolchain's prebuilt libraries.

## Warm and cold calls

The board is a clone with CPUID 0x412FC230. Its flash sits behind a cache
with 32-byte lines and a capacity between 16 and 32 KB. A read that hits the
cache is as fast as SRAM. A miss waits for the flash, about 113 cycles. The
"Flash read cost" table in the results file measures this. A genuine
STM32F103 has no such cache. Its timings differ, by the most for tables and
for code that runs rarely.

Warm numbers come first. The untimed first call has already loaded the
function's code and tables into the cache. Cold rows flush the
cache before each sample by reading 32 KB through it. The function's code
and tables then come from flash:

| Function | Cycles | Cold, cycles |
|---|--:|--:|
| `fu_crc32`, 256 B | {cy}`fu_crc32, 256 B` | {cy}`fu_crc32, 256 B @ cold` |
| `fu_crc32`, 256 B, `FU_CRC_SMALL` | {cy}`crc32 nibble table (small), 256 B` | {cy}`crc32 nibble table (small), 256 B @ cold` |
| `fm_sin_q15` | {cy}`fm_sin_q15` | {cy}`fm_sin_q15 @ cold` |
| `arm_sin_q15` | {cy}`arm_sin_q15` | {cy}`arm_sin_q15 @ cold` |
| `fm_sinf` | {cy}`fm_sinf` | {cy}`fm_sinf @ cold` |
| newlib `sinf` | {cy}`sinf` | {cy}`sinf @ cold` |

A function you call rarely runs cold, and then its table size matters more
than its warm cycle count. `fu_crc32` reads 4 KB of tables, and 64 B with
`FU_CRC_SMALL` defined. In the table, the faster of the two when warm is the
slower one when cold. `FM_LUT_IN_RAM` puts flexmath's tables in SRAM,
where the flash cache does not matter.

## Errors

Errors are measured on the host. The library and CMSIS-DSP are compiled
from the same sources as on the bench. CMSIS-DSP uses its default flags,
without `ARM_MATH_ROUNDING`. The reference is computed in `double`, except
for sums of products, which use an exact 128-bit integer reference.

The number of inputs depends on the function:

| Functions | Inputs |
|---|---|
| Scalar q15, one argument | all inputs |
| Scalar q15, two arguments | all pairs, or a regular grid of pairs |
| Scalar q31, Q16.16 and float | $10^6$ to $10^7$ seeded inputs, plus the edge cases |
| Block functions | $10^5$ to $10^6$ blocks or samples |

`make exhaustive` runs most scalar functions over all $2^32$ inputs, which
covers all 32-bit arguments and all pairs of q15 arguments.

Errors are in LSB of the function's own output format, or in ULP for float
results. One ULP is the gap between a float and the next one of the same
sign. The bias is the mean signed error.

Each header states its functions' error bound, and the tests fail when a
result passes it. The measured maxima on the performance pages are at or
below the bound.

# Measurement

The flexmath page lists {c:func}`fm_sin_q15` at {cy}`fm_sin_q15` cycles on
the STM32F103. A cycle count means little without its conditions. This one is
the median of 256 calls, with the code already in the flash cache and
interrupts off, and it includes the call and the return.

`make bench-run` takes these measurements on a board and writes
`docs/results/f103.md`, or `docs/results/h562.md` with `BENCH_TARGET=h562`.
`make accuracy` measures the errors on the host and writes
`docs/accuracy.md`. `make accuracy-fpu` adds `docs/accuracy-fpu.md` for the
FPU paths. The performance pages read their numbers from these files.

## Counting cycles

The Cortex-M3 and M33 count core clock cycles in a free-running 32-bit
register of the debug unit, `DWT->CYCCNT`. The bench firmware runs on an
STM32F103 at 72 MHz, with 2 flash wait states and the prefetch buffer on. It
also runs on an STM32H562 at 250 MHz, with 5 wait states, the prefetch
buffer and the 8 KB instruction cache on.

A case first runs once without timing, to load its code and tables into the
cache. Then interrupts go off, and the function is called for 256 inputs
from a generator with a fixed seed. Run the firmware twice and it times the
same inputs.

The counter is read before and after each call, and the cost of the two
reads is subtracted. The firmware keeps the minimum, median and maximum. The
median is the middle of the sorted times, and one slow sample does not move
it.

The firmware is built with `-O2` and newlib-nano, without link-time
optimisation. A library function is timed as a real call, the kind your code
makes. Rows marked "(inline)" time the function inlined into the timing
loop.

Compiler barriers pin the input after the first counter read and the result
before the second. The compiler can still slip an instruction in between,
and that instruction then counts too. `make bench-windows` lists what sits
between the two reads for each case. The `empty, int16 arg` row holds a
single one-cycle instruction, and reads {cy}`empty, int16 arg`.

Each case also hashes its outputs, and the firmware compares the hash with
the same code run on the host (`make golden`). A row cannot look fast by
computing something else, or by letting the compiler drop the work.

A call can move by up to 2 cycles between two builds of the firmware,
because the code lands at different addresses. Differences that small are
noise.

### Baselines

CMSIS-DSP is built from source with the same compiler flags, and its block
functions with `ARM_MATH_LOOPUNROLL`. On the Cortex-M3 it runs its generic C
code. On the Cortex-M33, CMSIS-DSP and CMSIS-NN use their DSP-extension and
FPU code. newlib's libm and libgcc are the toolchain's prebuilt libraries.

## Warm and cold calls

The STM32F103 board is a clone, CPUID {bm}`CPUID`, with a feature the
datasheet does not mention. Its flash sits behind a cache with 32-byte lines
and a capacity between 16 and 32 KB.

A read that hits the cache takes as long as one from SRAM. A miss waits for
the flash, and the "Flash read cost" table in the results file says how
long. A genuine STM32F103 has no such cache, and its timings differ most for
tables and for code that runs rarely.

The performance pages show warm numbers, with the code and tables already
loaded by the untimed first call. Cold rows flush the cache before each
sample by reading 32 KB through it. The function then fetches its code and
tables from flash.

| Function | Cycles | Cold, cycles |
|---|--:|--:|
| `fu_crc32`, 256 B | {cy}`fu_crc32, 256 B` | {cy}`fu_crc32, 256 B @ cold` |
| `fu_crc32`, 256 B, `FU_CRC_SMALL` | {cy}`crc32 nibble table (small), 256 B` | {cy}`crc32 nibble table (small), 256 B @ cold` |
| `fm_sin_q15` | {cy}`fm_sin_q15` | {cy}`fm_sin_q15 @ cold` |
| `arm_sin_q15` | {cy}`arm_sin_q15` | {cy}`arm_sin_q15 @ cold` |
| `fm_sinf` | {cy}`fm_sinf` | {cy}`fm_sinf @ cold` |
| newlib `sinf` | {cy}`sinf` | {cy}`sinf @ cold` |

A function you call rarely runs cold, and then its table size can matter
more than its warm cycle count. `fu_crc32` reads 4 KB of tables, and 64 B
with `FU_CRC_SMALL` defined. In the table, the faster of the two when warm
is the slower one when cold. `FM_LUT_IN_RAM` moves flexmath's tables to
SRAM, where the flash cache plays no part.

The STM32H562 has an 8 KB instruction cache in front of its flash. Cold rows
on that board start from an invalidated cache.

## Errors

For the errors, the library and CMSIS-DSP are compiled for the host from the
same sources as the bench firmware. CMSIS-DSP keeps its default flags,
without `ARM_MATH_ROUNDING`. The reference is computed in `double`. Sums of
products get an exact 128-bit integer reference instead, because `double`
would round them.

The inputs tried depend on the kind of function.

| Functions | Inputs |
|---|---|
| Scalar q15, one argument | all inputs |
| Scalar q15, two arguments | all pairs, or a regular grid of pairs |
| Scalar q31, Q16.16 and float | $10^6$ to $10^7$ seeded inputs, plus the edge cases |
| Block functions | $10^5$ to $10^6$ blocks or samples |

`make exhaustive` goes further and runs most scalar functions over all
$2^32$ inputs. That covers all 32-bit arguments and all pairs of q15
arguments.

Errors are in LSB of the function's own output format, or in ULP for float
results. One ULP is the gap between a float and its neighbour away from
zero. The bias is the mean signed error.

Each header states its functions' error bound, and the tests fail when a
result exceeds it. The measured maxima on the performance pages sit at or
below the bound.

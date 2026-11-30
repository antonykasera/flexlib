# flexutils

| Task | Function |
|---|---|
| Count leading or trailing zeros | {c:func}`fu_clz`, {c:func}`fu_ctz` |
| Count set bits | {c:func}`fu_popcount` |
| Reverse bits, swap bytes | {c:func}`fu_rbit`, {c:func}`fu_bswap32` |
| Read a big-endian 16-bit field | {c:func}`fu_load_be16` |
| Write a little-endian 32-bit value | {c:func}`fu_store_le32` |
| Sign-extend a 12-bit field | {c:func}`fu_sext` |
| Print an integer without printf | {c:func}`fu_fmt_u32`, {c:func}`fu_fmt_i32` |
| Print a Q16.16 value | {c:func}`fu_fmt_q16` |
| Format a line of text | {c:func}`fu_snprintf` |
| Parse an integer | {c:func}`fu_parse_u32`, {c:func}`fu_parse_i32` |
| Parse a Q16.16 value | {c:func}`fu_parse_q16` |
| Check a Modbus RTU frame | {c:func}`fu_crc16_modbus` |
| Compute a zlib CRC-32 | {c:func}`fu_crc32` |
| Pass bytes from an interrupt to the main loop | {c:func}`fu_ring_put`, {c:func}`fu_ring_read` |
| Collect bytes from a circular DMA | {c:func}`fu_ring_from_dma` |
| Queue fixed-size messages | {c:func}`fu_queue_push`, {c:func}`fu_queue_pop` |
| Frame a packet for a serial link | {c:func}`fu_cobs_encode` |
| Decode frames byte by byte | {c:func}`fu_cobs_rx_byte` |
| Debounce one button | {c:func}`fu_debounce` |
| Debounce 32 inputs at once | {c:func}`fu_debounce32` |
| Draw a random number below n | {c:func}`fu_xoshiro128_below` |
| Start a second random stream | {c:func}`fu_xoshiro128_jump` |

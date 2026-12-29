# WKB linestring point-count overflow (tg.c `parse_wkb_posns`)

`wkb-linestring-count-overflow.bin` is a `fuzz_binary` input (first byte is the harness's index selector,
the rest is WKB: LINESTRING, little endian, count = 0x20000000, no coordinates).

In `parse_wkb_posns` (tg.c ~13870) `count*2*8` is computed in 32-bit unsigned arithmetic, so a count that is a
multiple of 2^28 wraps to 0. The `len-i >= count*2*8` size check passes with no data, `npoints` is set to
the huge count, and `tg_line_new_ix` then allocates/copies `npoints*16` bytes (about 8.5 GiB) from a
20-byte buffer: libFuzzer reports out-of-memory (`malloc(12884901992)` at `series_new`, tg.c:2205), and
without the rss limit the copy reads far past the input.

Fix: do the size check in `size_t` (`(size_t)count*16`) before using the direct-pointer path.

## Other reproducers here

- `geobin-featurecollection-nfeats-alloc.bin`: `parse_geobin` (tg.c:16105) reads a 4-byte feature count and calls
  `tg_malloc(nfeats*8)` before checking the data; 0xffffffff asks for 32 GiB. Under libFuzzer's default
  `-malloc_limit_mb=2048` this is an "out-of-memory" report (`malloc(34359738360)`). Raising the limit does not
  help: the library then `memset`s the whole 32 GiB, so libFuzzer's `-rss_limit_mb` (2048) reports it instead, and
  `-malloc_limit_mb=0` means "same as the rss limit", not "no limit". It is a real allocation bomb on untrusted
  input, so the Mayhemfile does not hide it with a flag or an input filter.
- `geobin-fullrect-dims255-stack-overflow.bin`: `tg_geobin_fullrect` (tg.c:16458) copies `8*geobin[1]` bytes into
  the caller's `double[4]`; dims 255 overflows the stack (ASan stack-buffer-overflow).
- `parse_wkb_posns` count overflow: see `wkb-linestring-count-overflow.bin` (heap-buffer-overflow in `process_points`
  when the length check is bypassed).
- `check_parse_posns` (tg.c:8616) out-of-bounds read: seen by Mayhem in `fuzz-binary` and `fuzz-parse`; no local reproducer yet.

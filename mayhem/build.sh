#!/usr/bin/env bash
# mayhem/build.sh — build tg's fuzz harnesses (sanitized) and its upstream test suite (normal flags).
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/mayhem/out"
mkdir -p "$OUT/test" "$OUT/fuzz"

# ---- 1) sanitized project object (single translation unit, amalgamated) + leak-sanitizer hook
# SanCov on the library itself (SANITIZER_FLAGS carries no coverage flags); the standalone build gets a
# plain object since it has no libFuzzer runtime to provide the coverage callbacks.
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link -c tg.c -o "$OUT/fuzz/tg.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 -c tg.c -o "$OUT/fuzz/tg_sa.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OUT/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/fuzz/standalone_main.o"

# ---- 2) harnesses, each linked with libFuzzer and with the standalone driver
for h in fuzz_parse fuzz_text_ix fuzz_binary; do
    $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 $LIB_FUZZING_ENGINE "mayhem/$h.c" "$OUT/fuzz/tg.o" \
        "$OUT/fuzz/lsan_off.o" -lm -lstdc++ -o "/mayhem/$h"
    $CC $SANITIZER_FLAGS $DEBUG_FLAGS -O1 "mayhem/$h.c" "$OUT/fuzz/standalone_main.o" "$OUT/fuzz/tg_sa.o" \
        "$OUT/fuzz/lsan_off.o" -lm -lstdc++ -o "/mayhem/$h-standalone"
done

# ---- 3) upstream test suite, project's NORMAL flags (no sanitizers); test.sh only runs it
(cd tests && bash ./genrelations.sh)
T="-O0 -g2 -Wall -Wextra -fstrict-aliasing -DTG_NOAMALGA $COVERAGE_FLAGS"
$CC $T -c tg.c -o "$OUT/test/tg.o"
$CC $T -c deps/json.c -o "$OUT/test/json.o"
$CC $T -c deps/fp.c -o "$OUT/test/fp.o"
for f in tests/test_*.c; do
    n=$(basename "$f" .c)
    $CC $T "$f" "$OUT/test/tg.o" "$OUT/test/json.o" "$OUT/test/fp.o" -lm -o "$OUT/test/$n"
done

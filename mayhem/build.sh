#!/usr/bin/env bash
#
# mayhem/build.sh — build pg_cron's fuzz harness, its parser self-test, and the real extension.
#
# pg_cron is a PostgreSQL extension; its only own input parser is the cron schedule parser in
# src/entry.c + src/misc.c, which needs nothing from PostgreSQL except elog() (see
# mayhem/stub/postgres.h). Those two upstream files are compiled directly, instrumented, into the
# harness. The whole extension is also built and installed with upstream's own PGXS Makefile and
# normal flags (no sanitizers: an ASan .so does not load into a plain postmaster), so test.sh can
# run upstream's pg_regress suite against it.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"

cd "$SRC"
OUT="$SRC/mayhem/out"            # gitignored (mayhem/.gitignore); recreated on every run
mkdir -p "$OUT/fuzz" "$OUT/test"

INC=(-I"$SRC/mayhem/stub" -I"$SRC/include" -I"$SRC/mayhem")
PARSER=("$SRC/src/entry.c" "$SRC/src/misc.c")

# 1) Project sources + harness, sanitized, DWARF 3.
# -fsanitize=fuzzer-no-link: SanCov edge counters on the parser itself (unconditional, also when
# SANITIZER_FLAGS is empty), or the fuzzer runs blind.
FUZZ_CFLAGS="$SANITIZER_FLAGS -fsanitize=fuzzer-no-link $DEBUG_FLAGS -O1"
objs=()
for f in "${PARSER[@]}" "$SRC/mayhem/fuzz_parse_cron_entry.c"; do
  o="$OUT/fuzz/$(basename "${f%.c}").o"
  $CC $FUZZ_CFLAGS "${INC[@]}" -c "$f" -o "$o"
  objs+=("$o")
done
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/fuzz/standalone_main.o"

# 2) libFuzzer binary + run-once standalone reproducer.
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "${objs[@]}" "$OUT/fuzz/lsan_off.o" \
  -o "$SRC/fuzz_parse_cron_entry"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS "${objs[@]}" "$OUT/fuzz/standalone_main.o" "$OUT/fuzz/lsan_off.o" \
  -o "$SRC/fuzz_parse_cron_entry-standalone"

# 3) Known-answer self-test of the parser, NORMAL flags (no sanitizers).
$CC -O2 $COVERAGE_FLAGS "${INC[@]}" "${PARSER[@]}" "$SRC/mayhem/cron_selftest.c" \
  -o "$OUT/test/cron_selftest"

# 4) The real extension (all of src/*.c), upstream Makefile, NORMAL flags, installed into the
# image's PostgreSQL (directories made writable by the Dockerfile) for `make installcheck`.
# with_llvm=no: skip the JIT bitcode, which needs the exact clang version PostgreSQL was built with.
make -j"$MAYHEM_JOBS" with_llvm=no
make install with_llvm=no

#!/usr/bin/env bash
#
# mayhem/build.sh — host (x86) build of TWiLight Menu++'s file parsers for fuzzing.
#
# Upstream only builds Nintendo DS binaries with devkitARM/libnds, so this compiles the
# parser sources themselves, unmodified, against a small libnds stand-in header set in
# mayhem/shim/ (placed first on the include path). Targets:
#   font      romsel_dsimenutheme/arm9/source/graphics/FontGraphic.cpp  (NFTR font loader)
#   language  romsel_dsimenutheme/arm9/source/language.cpp + inifile     (language.ini → langInit)
#   inifile   universal/source/common/inifile.cpp                        (shared INI parser)
#   font_aktheme romsel_aktheme/arm9/source/graphics/FontGraphic.cpp     (Acekard/R4 theme NFTR loader)
# plus mayhem/selftest.cpp (normal flags), the functional oracle mayhem/test.sh runs.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OUT="$SRC/mayhem/out"
rm -rf "$OUT"
mkdir -p "$OUT/fuzz" "$OUT/test"

# newlib's vasiprintf (stringtool.cpp) is glibc's vasprintf.
DEFS="-Dvasiprintf=vasprintf"
INC="-I$SRC/mayhem/shim -I$SRC/universal/include -I$SRC/romsel_dsimenutheme/arm9/source"
CXXSTD="-std=gnu++20"

FONT_SRC="romsel_dsimenutheme/arm9/source/graphics/FontGraphic.cpp"
LANG_SRC="romsel_dsimenutheme/arm9/source/language.cpp"
INI_SRC="universal/source/common/inifile.cpp universal/source/common/stringtool.cpp"

AK_INC="-I$SRC/mayhem/shim -I$SRC/universal/include -I$SRC/romsel_aktheme/arm9/source"
AK_FONT_SRC="romsel_aktheme/arm9/source/graphics/FontGraphic.cpp"

# compile <outdir> <flags> <sources...>: one object per source into <outdir>.
compile() {
  local dir="$1" flags="$2"; shift 2
  local s o
  for s in "$@"; do
    o="$dir/$(echo "$s" | tr '/' '_').o"
    case "$s" in
      *.c) $CC $flags $DEFS $INC -c "$SRC/$s" -o "$o" ;;
      *)   $CXX $flags $CXXSTD $DEFS $INC -c "$SRC/$s" -o "$o" ;;
    esac
  done
}

# 1) Project sources + shim, sanitized and instrumented.
FFLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS -O1 -fsanitize=fuzzer-no-link"
compile "$OUT/fuzz" "$FFLAGS" $FONT_SRC $LANG_SRC $INI_SRC mayhem/shim/tonccpy_host.c
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c "$SRC/mayhem/lsan_off.cc" -o "$OUT/fuzz/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OUT/fuzz/standalone_main.o"

F="$OUT/fuzz"
FONT_OBJS="$F/$(echo $FONT_SRC | tr / _).o $F/mayhem_shim_tonccpy_host.c.o"
INI_OBJS="$F/universal_source_common_inifile.cpp.o $F/universal_source_common_stringtool.cpp.o"
LANG_OBJS="$F/$(echo $LANG_SRC | tr / _).o $INI_OBJS"

# The Acekard/R4 theme has its own FontGraphic class: build it with that sub-app's include path.
$CXX $FFLAGS $CXXSTD $DEFS $AK_INC -c "$SRC/$AK_FONT_SRC" -o "$OUT/fuzz/ak_FontGraphic.o"

# 2) Each harness twice: libFuzzer binary + run-once standalone reproducer.
link_harness() {
  local name="$1" inc="$2"; shift 2
  $CXX $FFLAGS $CXXSTD $DEFS $inc -c "$SRC/mayhem/harnesses/fuzz_$name.cpp" -o "$F/fuzz_$name.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$F/fuzz_$name.o" "$@" "$F/lsan_off.o" \
    -o "$SRC/mayhem/out/fuzz_$name"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$F/standalone_main.o" "$F/fuzz_$name.o" "$@" "$F/lsan_off.o" \
    -o "$SRC/mayhem/out/fuzz_$name-standalone"
}
link_harness font "$INC" $FONT_OBJS
link_harness language "$INC" $LANG_OBJS
link_harness inifile "$INC" $INI_OBJS
link_harness font_aktheme "$AK_INC" "$F/ak_FontGraphic.o" "$F/mayhem_shim_tonccpy_host.c.o"

# 3) Functional oracle with normal flags (no sanitizers).
TFLAGS="-O2 $COVERAGE_FLAGS"
compile "$OUT/test" "$TFLAGS" $FONT_SRC $LANG_SRC $INI_SRC mayhem/shim/tonccpy_host.c
$CXX $TFLAGS $CXXSTD $DEFS $INC "$SRC/mayhem/selftest.cpp" "$OUT"/test/*.o -o "$SRC/mayhem/out/twl_selftest"

ls -l "$SRC"/mayhem/out/fuzz_* "$SRC/mayhem/out/twl_selftest"

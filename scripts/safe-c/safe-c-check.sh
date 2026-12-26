#!/bin/sh
# Safe C front-end and object verification for PCRE2's library core.
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
BUILD=${SAFE_C_PLAIN_BUILD:-"$ROOT/build-safe-c-plain"}
SAFECXX=${SAFECXX:-${SAFEC:-}}
if [ -z "$SAFECXX" ]; then
  if [ -n "${SAFE_C_LOCAL:-}" ]; then
    SAFECXX=$SAFE_C_LOCAL
  elif command -v safecc >/dev/null 2>&1; then
    SAFECXX=$(command -v safecc)
  elif [ -x /Users/cristian/Tools/safe-c-macos-arm64/bin/safecc ]; then
    SAFECXX=/Users/cristian/Tools/safe-c-macos-arm64/bin/safecc
  else
    echo "safecc not found; set SAFECXX or SAFE_C_LOCAL" >&2
    exit 2
  fi
fi

if [ "$(uname)" = Darwin ]; then
  SDKROOT=${SDKROOT:-$(xcrun --show-sdk-path)}
  export SDKROOT
fi

version=$($SAFECXX --version 2>/dev/null | head -1 || true)
case $version in
  *"Safe C 0.5.30"*) ;;
  *) echo "Safe C 0.5.30 is required (found: $version)" >&2; exit 2 ;;
esac

if [ ! -f "$ROOT/deps/sljit/sljit_src/sljitLir.c" ]; then
  git -C "$ROOT" submodule update --init --recursive
fi
cmake -S "$ROOT" -B "$BUILD" -G Ninja \
  -DPCRE2_BUILD_PCRE2_8=ON -DPCRE2_BUILD_PCRE2_16=ON \
  -DPCRE2_BUILD_PCRE2_32=ON -DPCRE2_SUPPORT_JIT=ON \
  -DPCRE2_BUILD_PCRE2GREP=OFF

# safecc's library-types directory contains a prebuilt PCRE2 header.  Put the
# generated project header first through an isolated HOME so declarations are
# checked against this source tree, not against a different PCRE2 version.
SAFE_HOME=${SAFE_C_HOME:-"$BUILD/safe-c-home"}
mkdir -p "$SAFE_HOME/.safe-c/types" "$BUILD/safe-c-logs"
ln -sf "$BUILD/interface/pcre2.h" "$SAFE_HOME/.safe-c/types/pcre2.h"
export HOME=$SAFE_HOME

sources='pcre2_auto_possess.c pcre2_chkdint.c pcre2_compile.c pcre2_compile_cgroup.c pcre2_compile_class.c pcre2_config.c pcre2_context.c pcre2_convert.c pcre2_dfa_match.c pcre2_error.c pcre2_extuni.c pcre2_find_bracket.c pcre2_jit_compile.c pcre2_maketables.c pcre2_match.c pcre2_match_data.c pcre2_match_next.c pcre2_newline.c pcre2_ord2utf.c pcre2_pattern_info.c pcre2_script_run.c pcre2_serialize.c pcre2_string_utils.c pcre2_study.c pcre2_substitute.c pcre2_substring.c pcre2_tables.c pcre2_ucd.c pcre2_valid_utf.c pcre2_xclass.c pcre2posix.c'

run_one() {
  width=$1
  file=$2
  mode=$3
  name=$(basename "$file" .c)
  log="$BUILD/safe-c-logs/$width-$name-$mode.log"
  "$SAFECXX" -fsafe-c -fsafe-c-bounds=runtime \
    -fsyntax-only -ferror-limit=0 -Wno-unused-unsafe \
    -mllvm -safe-c-ownership=false \
    -DHAVE_CONFIG_H -DPCRE2_CODE_UNIT_WIDTH=$width -DPCRE2_STATIC \
    -I"$BUILD/interface" -I"$BUILD/src" -I"$ROOT/src" -std=gnu11 \
    "$file" >"$log" 2>&1 || {
      cat "$log" >&2
      return 1
    }
  if grep -q 'error:\|warning:' "$log"; then
    cat "$log" >&2
    return 1
  fi
}

# The object branch needs a separate command because -fsyntax-only and -c are
# mutually exclusive.  Keep the front-end command simple and auditable.
run_object() {
  width=$1
  file=$2
  name=$(basename "$file" .c)
  out="$BUILD/safe-c-objects/$width"
  mkdir -p "$out"
  log="$BUILD/safe-c-logs/$width-$name-object.log"
  "$SAFECXX" -fsafe-c -fsafe-c-bounds=runtime -O1 -g \
    -fno-safe-c-link-check -Wno-unused-unsafe \
    -mllvm -safe-c-ownership=false \
    -DHAVE_CONFIG_H -DPCRE2_CODE_UNIT_WIDTH=$width -DPCRE2_STATIC \
    -I"$BUILD/interface" -I"$BUILD/src" -I"$ROOT/src" -std=gnu11 \
    -c "$file" -o "$out/$name.o" >"$log" 2>&1 || {
      cat "$log" >&2
      return 1
    }
  if grep -q 'error:\|warning:' "$log"; then
    cat "$log" >&2
    return 1
  fi
}

for width in 8 16 32; do
  for name in $sources; do
    run_one "$width" "$ROOT/src/$name" frontend
  done
  run_one "$width" "$BUILD/src/pcre2_chartables.c" frontend
  if [ "${SAFE_C_OBJECTS:-0}" = 1 ]; then
    for name in $sources; do
      run_object "$width" "$ROOT/src/$name"
    done
    run_object "$width" "$BUILD/src/pcre2_chartables.c"
  fi
done

if [ "${SAFE_C_OWNERSHIP:-0}" = 1 ]; then
  : >"$BUILD/safe-c-logs/ownership-counts.txt"
  for width in 8 16 32; do
    for name in $sources; do
      log="$BUILD/safe-c-logs/$width-$name-ownership.log"
      # shellcheck disable=SC2086
      "$SAFECXX" -fsafe-c -fsafe-c-bounds=runtime -fsyntax-only \
        -ferror-limit=0 -Wno-unused-unsafe \
        -DHAVE_CONFIG_H -DPCRE2_CODE_UNIT_WIDTH=$width -DPCRE2_STATIC \
        -I"$BUILD/interface" -I"$BUILD/src" -I"$ROOT/src" -std=gnu11 \
        "$ROOT/src/$name" >"$log" 2>&1 || true
      count=$(grep -c 'error:' "$log" || true)
      echo "$width $name $count" >>"$BUILD/safe-c-logs/ownership-counts.txt"
    done
  done
fi

echo "Safe C front-end gate passed for 8-, 16-, and 32-bit PCRE2."
[ "${SAFE_C_OBJECTS:-0}" != 1 ] || echo "Safe C object compilation passed for all library translation units."

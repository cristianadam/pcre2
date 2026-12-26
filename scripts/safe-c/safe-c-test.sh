#!/bin/sh
# Build and run PCRE2's Safe C library against the complete test corpus.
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

SAFE_HOME=${SAFE_C_HOME:-"$BUILD/safe-c-home"}
export HOME=$SAFE_HOME
export SAFECXX
SAFE_C_OBJECTS=1 "$ROOT/scripts/safe-c/safe-c-check.sh"

cmake --build "$BUILD" --parallel 4

# Archive the Safe C objects into independent libraries.  The ordinary test
# harness and other support objects can still be linked with stock Clang.
for width in 8 16 32; do
  out="$BUILD/safe-c-objects/$width"
  ar rcs "$BUILD/libpcre2-$width-safec.a" $(find "$out" -name '*.o' ! -name 'pcre2posix.o' -print | sort)
done

HARNESS="$BUILD/safe-c-harness"
rm -rf "$HARNESS"
mkdir -p "$HARNESS"
cp "$ROOT/src/pcre2test.c" "$ROOT/src/pcre2test_inc.h" \
   "$ROOT/src/pcre2_printint_inc.h" "$HARNESS/"

# pcre2test directly inspects PCRE2's private structures.  Use temporary
# harness-only compatibility copies so its layout matches the Safe C library.
# These edits do not touch the library or relax any library check.
HARNESS=$HARNESS python3 - <<'PY'
import os
from pathlib import Path

h = Path(os.environ['HARNESS'])

def edit(name, replacements):
    p = h / name
    s = p.read_text()
    for old, new in replacements:
        if old not in s:
            raise SystemExit(f'missing harness compatibility pattern in {name}: {old}')
        s = s.replace(old, new)
    p.write_text(s)

edit('pcre2test.c', [
    ('static const char *newlines[] = { "DEFAULT", "CR", "LF", "CRLF", "ANY", "ANYCRLF", "NUL" };',
     'static const char *newlines[7] = { "DEFAULT", "CR", "LF", "CRLF", "ANY", "ANYCRLF", "NUL" };'),
    ('strcpy(ucname, coptlist[i].name);', 'strlcpy(ucname, coptlist[i].name, sizeof(ucname));'),
    ('strcpy(nam_buf, coptlist[i].name);', 'strlcpy(nam_buf, coptlist[i].name, sizeof(nam_buf));'),
    ('strcpy(buff, maxs);', 'strlcpy(buff, maxs, max + 1);'),
    ('buff += sprintf(buff, "%s%s", sep, PRIV(utt_names) + ff[i]);',
     'buff += snprintf(buff, 4096, "%s%s", sep, PRIV(utt_names) + ff[i]);'),
    ('(void)sprintf(buff, ")");', '(void)snprintf(buff, 2, ")");'),
    ('main(int argc, char **argv)', 'main(int argc, char **__counted_by(1024) argv)'),
    ("argv[op][0] == '-' && argv[op][1] != 0", "*argv[op] == '-' && strlen(argv[op]) > 1"),
    ('(int)(val - 1 - arg)', '(int)strcspn(arg, "=")'),
])

edit('pcre2test_inc.h', [
    ("uint8_t *colon = (uint8_t *)strchr((const char *)pp, ':');",
     "uint8_t *colon;\n        __unsafe { colon = __unsafe_forge_single(uint8_t *, strchr((const char *)pp, ':')); }"),
    ('strncpy((char *)pbuffer8, (char *)(buffer + 1), patlen + 1);',
     'strlcpy((char *)pbuffer8, (char *)(buffer + 1), patlen + 1);'),
    ('strncpy((char *)locale_name, (char *)pat_patctl.locale + 1, sizeof(locale_name));',
     'strlcpy((char *)locale_name, (char *)pat_patctl.locale + 1, sizeof(locale_name));'),
    ('strcpy((char *)pbuffer8, (char *)nptr);',
     'strlcpy((char *)pbuffer8, (char *)nptr, namelen + 1);'),
])

edit('pcre2_printint_inc.h', [
    ('static const char *OP_names[] = { OP_NAME_LIST };',
     'static const char *OP_names[OP_TABLE_LENGTH] = { OP_NAME_LIST };'),
])
PY

printf '#include <pcre2test.c>\n' >"$HARNESS/pcre2test-wrapper.c"

# Relaxed diagnostics are needed only for the legacy test harness.  The
# harness still uses Safe C private layouts; library objects were built with
# runtime bounds checks and the full front-end gate above.
"$SAFECXX" -fsafe-c -fsafe-c-bounds=proven \
  -fbounds-safety-relaxed-system-headers -fno-safe-c-link-check \
  -mllvm -safe-c-ownership=false -Wno-unused-unsafe -O1 -g \
  -DHAVE_CONFIG_H -DPCRE2_STATIC -isystem "$HARNESS" \
  -I"$BUILD/interface" -I"$BUILD/src" -iquote "$ROOT/src" -std=gnu11 \
  -c "$HARNESS/pcre2test-wrapper.c" -o "$HARNESS/pcre2test.o"

if [ -n "${READLINE_LIB:-}" ]; then
  readline=$READLINE_LIB
elif [ -n "${SDKROOT:-}" ] && [ -f "$SDKROOT/usr/lib/libreadline.tbd" ]; then
  readline=$SDKROOT/usr/lib/libreadline.tbd
else
  readline=-lreadline
fi

STOCK_CC=${STOCK_CC:-cc}
arch_flags=
if [ "$(uname)" = Darwin ] && [ "$(uname -m)" = arm64 ]; then
  arch_flags=-arch\ arm64
fi
# shellcheck disable=SC2086
"$STOCK_CC" $arch_flags "$HARNESS/pcre2test.o" \
  -o "$HARNESS/pcre2test-safe" $readline \
  "$BUILD/safe-c-objects/8/pcre2posix.o" \
  "$BUILD/libpcre2-8-safec.a" "$BUILD/libpcre2-16-safec.a" \
  "$BUILD/libpcre2-32-safec.a"

if [ "${SAFE_C_PLAIN_TESTS:-0}" = 1 ]; then
  ctest --test-dir "$BUILD" --output-on-failure
fi

if [ "${SAFE_C_RUN_TESTS:-1}" = 1 ]; then
  for width in 8 16 32; do
    (cd "$BUILD" && "$ROOT/RunTest" --pcre2test "$HARNESS/pcre2test-safe" -$width)
  done
fi

echo "Safe C build and runtime verification completed."

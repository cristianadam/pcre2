# PCRE2 Safe C port

This tree contains a Safe C port of PCRE2's library core, including the 8-,
16-, and 32-bit APIs, the interpreter/DFA matchers, serialization, pattern
conversion, POSIX wrapper, JIT compiler, and the bundled sljit sources used by
the JIT.  Command-line tools and the test framework are not part of the
library safety gate.

The port was verified with **Safe C 0.5.30** on macOS/arm64.  On macOS, set
`SDKROOT=$(xcrun --show-sdk-path)` before compiling.  The scripts locate
`safecc` through `SAFECXX`, `SAFEC`, `SAFE_C_LOCAL`, `PATH`, or the documented
`~/Tools/safe-c-*` installation convention.

## Scope and annotation model

- All 31 library translation units per code-unit width pass the front-end
  gate with zero errors and zero warnings.  This includes generated character
  tables and the POSIX wrapper.
- Public structure layouts and the public C ABI are unchanged for stock
  compilers.  Safe C annotations are behind `PCRE2_*` macros in `pcre2.h.in`
  and private macros in internal headers.
- Caller buffers with explicit lengths are followed through bounded views.
  APIs which also accept `PCRE2_ZERO_TERMINATED` use an unchecked borrow at
  entry and forge the actual view only after resolving the length.
- Variable-sized allocations use explicit byte extents.  In particular,
  compiled-code, name-table, substring, conversion, frame, and DFA workspace
  views use byte counts rather than code-unit counts where required by Safe C.
- The legacy `ovector[131072]` ceilings are flexible arrays only in Safe C
  builds.  This avoids making each variable-sized frame appear to be more than
  1 MB to the runtime checker.  Stock builds retain the original arrays and
  layout.  The Safe C alignment probe uses an equivalent pointer/size union.
- Opaque allocator, OS, generated-code, and raw-cursor conversions are confined
  to small documented `__unsafe` helpers.  There is no `safe_c legacy` or
  blanket `__unsafe` suppression in the library port.
- Safe C objects are built with `-O1`.  Unoptimized Safe C builds have very
  large recursive compiler frames because bounded pointers are fat pointers;
  `-O1` keeps the deep-nesting tests within the stack while retaining runtime
  bounds checks.

## Verification

From the repository root:

```sh
export SDKROOT=$(xcrun --show-sdk-path)  # macOS
SAFECXX=/path/to/safecc SAFE_C_OBJECTS=1 scripts/safe-c/safe-c-check.sh
SAFECXX=/path/to/safecc SAFE_C_PLAIN_TESTS=1 scripts/safe-c/safe-c-test.sh
```

`safe-c-check.sh` performs the front-end gate and, when `SAFE_C_OBJECTS=1`,
compiles every in-scope translation unit to an object.  `safe-c-test.sh` builds
independent Safe C archives, links them with the test harness, and runs the
complete `RunTest` corpus at 8, 16, and 32 bits.  Set `SAFE_C_RUN_TESTS=0` to
skip only the runtime corpus, or `SAFE_C_PLAIN_TESTS=1` to run stock CTest as
well.

The scripts use an isolated `HOME` containing a symlink to the generated
project `pcre2.h`.  Safe C 0.5.30 otherwise selects its own prebuilt PCRE2 type
header, which would check against different declarations.

The test harness directly inspects private PCRE2 structures.  The runtime script
therefore creates temporary harness-only compatibility copies under
`build-safe-c-plain/safe-c-harness`; these copies make the harness use the same
private layouts and provide bounded `argv` and string handling.  They are
regenerated on every run and are not library changes.  No library diagnostic is
suppressed by this step.

Verified results on the reference host:

- Front-end: **0 errors and 0 warnings** for all 31 units at each of 8, 16, and
  32 bits.
- Object compilation: all units compile successfully at all widths.
- Safe C runtime: **all tests passed** at 8, 16, and 32 bits, including JIT and
  POSIX tests.
- Stock build and CTest: **3/3 tests passed**.

## Ownership tier

The ownership-enabled tier is informational, not a gate, matching the reference
ports.  It still reports diagnostics for public pointer-to-pointer parameters,
borrowed fields in internal state, function-pointer conversions, and ownership
transfers.  The dominant categories are `SC0046` (pointer-to-pointer
parameters) and `SC0011` (borrowed pointers without an owner).  These are kept
visible rather than hidden with blanket `__unsafe` blocks.  The required
front-end tier uses `-mllvm -safe-c-ownership=false`; runtime verification uses
the resulting Safe C objects with runtime bounds checks enabled.

To record the informational counts:

```sh
SAFE_C_OWNERSHIP=1 scripts/safe-c/safe-c-check.sh
```

Counts and complete logs are written under `build-safe-c-plain/safe-c-logs`.

`.github/workflows/safe-c.yml` runs the front-end, object, Safe C runtime, and
stock regression gates on macOS/arm64 with Safe C 0.5.30.

## Benchmark

A separate Apple M2 Ultra/arm64 benchmark compared static CMake Release builds
with `-O3 -DNDEBUG` (stock Apple Clang 21 and Safe C 0.5.30/Clang 24), using
8-bit PCRE2 with JIT and Unicode enabled.  Values are medians of seven
interleaved rounds; match counts and checksums were identical.

| Workload | Stock | Safe C | Slowdown |
|---|---:|---:|---:|
| Compile literal | 0.188 µs | 0.496 µs | 2.64× |
| Compile character class/alternation | 0.596 µs | 1.171 µs | 1.97× |
| Compile backreference | 0.359 µs | 0.784 µs | 2.18× |
| Compile Unicode pattern | 1.821 µs | 2.723 µs | 1.50× |
| Global match, interpreter | 0.1739 ms/pass | 0.2733 ms/pass | 1.57× |
| Global JIT compilation | 3.410 µs | 3.455 µs | 1.01× |
| Global match, explicit JIT | 0.04880 ms/pass | 0.7530 ms/pass | 15.43× |
| Backtracking match, interpreter | 6.322 ms | 10.190 ms | 1.61× |
| Backtracking JIT compilation | 2.211 µs | 2.391 µs | 1.08× |
| Backtracking match, explicit JIT | 0.5471 ms | 0.5477 ms | 1.00× |

The explicit global-JIT Safe C result varied from 0.5456 to 0.9214 ms/pass;
no profiling was performed to attribute that overhead.  This was an 8-bit,
phase-level harness rather than an end-to-end `pcre2test` benchmark, and the
stock and Safe C builds used different compiler toolchains.  Raw results and
commands are in `build-safe-c-plain/bench-tmp/results/cmake-release/`.

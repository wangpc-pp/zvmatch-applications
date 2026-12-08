# Zvmatch Application Examples

This project provides example workloads and microbenchmarks for
Zvmatch (Vector Extension for Element-Set Matching), a draft RISC-V
extension at version 0.1. RISC-V builds support five implementations.

- Scalar C reference.
- Base RVV.
- Mixed Zvmatch in `run-zvmatch` and `bench-zvmatch`, choosing the form
  per workload.
- Zvmatch `.vx` only in `run-zvmatch-vx` and `bench-zvmatch-vx`.
- Zvmatch `.vs` only in `run-zvmatch-vs` and `bench-zvmatch-vs`.

AArch64 builds provide scalar C, NEON, and SVE2 implementations of the
same workload kernels and benchmark scenarios.

The validation driver covers nine application kernels with fixed examples
and deterministic randomized inputs. It uses 4099 elements so every vector
implementation executes partial final iterations at VLEN 128, 256, 512, and
1024. The `--short` mode checks each kernel at 24 input lengths from 0 to
513, including single-query matches, zero values, and untouched output
beyond the requested count.

## Application Validation Workloads

| Workload | Element | Key set | Mixed form | Motivation |
|---|---:|---:|---|---|
| Hugging Face BERT ASCII boundary classification | 8 bit | 38 punctuation/whitespace bytes | `.vs` | Discover removable whitespace and isolated punctuation |
| Unicode whitespace classification | 16 bit | 25 BMP whitespace code points | `.vs` | `WhitespaceSplit` and BERT normalization fast path |
| Hugging Face Split byte classification | 8 bit | 8 delimiters and whitespace bytes | `.vx` | Classify candidates for the tokenizer Split fast path |
| CSV delimiter scan | 8 bit | comma, CR, LF, quote | `.vx` | Row, column, and quoted-field boundary candidates |
| JSON byte classification | 8 bit | three classes of at most 8 bytes | `.vx` | Structural, whitespace, and quote/escape masks |
| HTTP delimiter scan | 8 bit | 8 separators | `.vx` | Header/token boundary candidates |
| Database `IN`-list | 16 bit | 12 values | `.vs` | Selective column membership |
| Image palette membership | 8 bit | 16 values | `.vs` | Pixel classification against a small palette |
| Network port membership | 16 bit | 4 ports | `.vx` | Protocol metadata filtering |

The CSV workload includes comma, CR, LF, and quote candidates. A complete CSV
parser must still carry quote state before interpreting those candidates. The
JSON workload returns structural, whitespace, and quote/escape classes; it
does not implement quote-state propagation or the complete parser.

See `TOKENIZERS.md` for the source-backed tokenizer analysis.

## Zvmatch Instruction Forms

Zvmatch requires `Zve32x` and `Zvl128b` and defines both instructions for
SEW=8 and SEW=16. For each active query element in `vs2`, the instruction
sets the destination mask bit if the element's bit pattern equals any
packed key and clears the bit otherwise.
[Zvmatch 0.1 draft, c22343f](https://github.com/wangpc-pp/riscv-isa-manual/blob/c22343f957cca709a3cf09f11c76a3008c4febf2/src/unpriv/zvmatch.adoc)

- `vmmatch.vx` reads `XLEN / SEW` packed keys from the integer register
  `rs1`. On RV64, this gives eight byte keys or four halfword keys.
- `vmmatch.vs` reads `128 / SEW` packed keys from bits 127:0 of the single
  vector register `vs1`. The block holds 16 byte keys or eight halfword keys
  independently of the query LMUL and VL.

Every key slot participates in each active comparison. Software fills unused
slots by repeating a valid key and handles empty sets separately. Larger
sets use multiple match instructions with `vmor.mm` to combine their masks.

The application classifiers use LMUL=4 for queries and LMUL=1 to load
`.vs` key blocks. They broadcast a valid key to fill each partial block,
use a tail-undisturbed load for the distinct keys, and reuse the blocks
across query chunks.

| Workload | `.vs` key blocks | Match and mask-OR operations per query chunk |
|---|---:|---|
| Tokenizer ASCII boundaries | 3 | 3 matches + 2 ORs |
| Tokenizer Unicode whitespace | 4 | 4 matches + 3 ORs |
| Database `IN`-list | 2 | 2 matches + 1 OR |
| Image palette membership | 1 | 1 match |

## Historical Per-Iteration Instruction Comparison

The October 2026 snapshot below used the mixed and pure `.vx` builds. It
counts static instructions executed by one steady-state, non-final
outer loop iteration in the optimized RISC-V binaries. One iteration processes
one RVV chunk and includes:

- `vsetvli`, query load, membership operations, result materialization, and
  result store;
- count and pointer updates plus the taken outer-loop back edge;
- the fully expanded inner key loop used by ordinary RVV for variable-size
  key sets.

Function entry, one-time key loading or packing, the final `ret`, test-driver
code, and checksum code are excluded. Scalar C is omitted because its loop
processes one element rather than one VLEN-dependent vector chunk.

The `Zvmatch (.vx only)` column implements every workload with packed scalar-key
`.vx` operations, splitting keys larger than one register into multiple packs
combined with `vmor.mm`. The recommended `Zvmatch` binary instead uses `.vs`
for sets larger than one RV64 packed register, and `.vx` where a single
packed register already covers the set.

| Workload | Plain RVV | Zvmatch | Zvmatch (.vx only) | Reduction (Zvmatch) | Reduction (.vx only) |
|---|---:|---:|---:|---:|---:|
| Tokenizer ASCII boundaries | 198 | 13 | 17 | 93.4% | 91.4% |
| Tokenizer Unicode whitespace | 134 | 16 | 22 | 88.1% | 83.6% |
| CSV delimiter scan | 16 | 9 | 9 | 43.8% | 43.8% |
| JSON classification | 34 | 15 | 15 | 55.9% | 55.9% |
| HTTP delimiter scan | 24 | 9 | 9 | 62.5% | 62.5% |
| Database `IN`-list | 69 | 12 | 14 | 82.6% | 79.7% |
| Image palette membership | 88 | 9 | 11 | 89.8% | 87.5% |
| Network port membership | 17 | 10 | 10 | 41.2% | 41.2% |

For the larger sets, `.vs` covers twice as many keys per match as RV64
`.vx`, reducing the number of matches and mask ORs. Ordinary RVV still needs
one comparison per distinct key. The 38-byte tokenizer class uses three
`.vs` groups instead of five `.vx` packs; the 25-entry whitespace class uses
four groups instead of seven packs; the database list uses two groups
instead of three packs; and the palette uses one group instead of two packs.

For sets that fit in one scalar register, both forms need exactly one match
per class. The mixed implementation uses `.vx` for CSV, HTTP, network ports,
and the three JSON classes so their keys can remain in scalar registers.

## Project Layout

- `src/workloads/*/kernel.c`: implementations for scalar C, RVV, Zvmatch,
  NEON, and SVE2;
- `src/workloads/*/keys.h`: each workload's key set;
- `src/workloads/*/bench/`: one source file per microbenchmark, named after its CLI case;
- `src/bench/`: common benchmark driver, fixtures, and case registry;
- `src/run.c`: deterministic validation driver and short-input boundary tests;
- `src/common/workloads.h`: kernel interfaces;
- `src/common/classification.h`, `src/common/search_bytes.h`,
  `src/common/bitmap.h`, `src/common/zvmatch_keys.h`, and
  `src/common/arm_match.h`: shared SIMD helpers;
- `cmake/*-toolchain.cmake`: RISC-V and AArch64 cross-compilation;
- `scripts/run-qemu.sh`: multi-VLEN execution and feature-gate test;
- `scripts/run-benchmarks.sh`: timing and cross-implementation result checks;
- `scripts/count-instructions.sh`: QEMU plugin instruction profiling.

`src/run.c` is compiled with loop and SLP vectorization disabled. This keeps the
dynamic vector instruction counts focused on the explicit application kernels
rather than on checksum and verification loops.

## Prerequisites

Proof-of-concept software:

- Specification: <https://github.com/wangpc-pp/riscv-isa-manual/tree/main-zvmatch>
- LLVM: <https://github.com/wangpc-pp/llvm-project/tree/main-riscv-zvmatch>
- QEMU: <https://github.com/wangpc-pp/qemu/tree/master-zvmatch>

Set these environment variables:

| Variable | Required | Description |
|---|---|---|
| `RISCV_CLANG` | yes | Clang executable with Zvmatch intrinsic support |
| `RISCV_SYSROOT` | yes | RISC-V Linux sysroot |
| `RISCV_GCC_TOOLCHAIN` | optional | GCC toolchain root used for runtime objects and libraries |
| `QEMU_RISCV64` | for execution | `qemu-riscv64` with Zvmatch support |
| `QEMU_INSN_PLUGIN` | for counting | `libinsn.so` plugin for the selected QEMU executable |
| `BUILD_DIR` | optional | Build directory, default `build` |
| `BUILD_JOBS` | optional | Parallel build jobs, default `nproc` |
| `VLENS` | optional | Space-separated validation widths in bits |
| `VLEN` | optional | Microbenchmark and profiling VLEN, default `128` |
| `QEMU_INSN_MATCHES` | optional | Instruction names counted by the plugin |

No source file or script contains a machine-specific tool path.

The validated QEMU snapshot builds its test plugins through Meson/Ninja.
Build the instruction plugin with the same QEMU source and build directory:

```sh
ninja -C /path/to/qemu/build tests/tcg/plugins/libinsn.so
export QEMU_INSN_PLUGIN=/path/to/qemu/build/tests/tcg/plugins/libinsn.so
```

This produces the API 7 plugin used by QEMU `11.0.93`.

## Build and Run

```sh
export RISCV_CLANG=/path/to/clang
export RISCV_SYSROOT=/path/to/riscv/sysroot
export RISCV_GCC_TOOLCHAIN=/path/to/riscv/toolchain
export QEMU_RISCV64=/path/to/qemu-riscv64
export QEMU_INSN_PLUGIN=/path/to/libinsn.so

./run.sh
scripts/count-instructions.sh build
```

Static linking is enabled by default. It can be disabled with
`-DZVMATCH_APPLICATIONS_STATIC_LINK=OFF`.

The QEMU script runs:

- the scalar binary once for each validation mode;
- plain RVV, mixed Zvmatch, pure `.vx`, and pure `.vs` at VLEN 128, 256, 512,
  and 1024;
- default and `--short` validation for every implementation;
- a feature-gate test that expects SIGILL from each Zvmatch binary when
  `zvmatch=false`.

### AArch64 Build and Run

Configure an AArch64 build directory with Clang and an AArch64 Linux
sysroot. Set `AARCH64_GCC_TOOLCHAIN` when Clang needs a separate GCC
installation for its linker and runtime libraries.

```sh
export AARCH64_CLANG=/path/to/clang
export AARCH64_SYSROOT=/path/to/aarch64/sysroot
export AARCH64_GCC_TOOLCHAIN=/path/to/aarch64/toolchain
export QEMU_AARCH64=/path/to/qemu-aarch64

cmake -S . -B build-aarch64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-aarch64 --parallel
cmake --build build-aarch64 --target run microbench
VLEN=256 scripts/run-benchmarks.sh build-aarch64 simdjson-stage1 1000
```

The build produces `run-scalar`, `run-neon`, `run-sve2` and their
`bench-*` counterparts. Scalar kernels are compiled with automatic
vectorization disabled. The `run` target validates NEON once and SVE2 at
128, 256, 512, 1024, and 2048 bits by default. `VLENS` overrides this list,
and `VLEN` selects a width for a microbenchmark or instruction count.
`VLEN` defaults to 128 bits.

For AArch64 instruction counts, set `QEMU_INSN_PLUGIN` to the plugin built
for `QEMU_AARCH64`, then run `scripts/count-instructions.sh build-aarch64`
or pass a workload and iteration count. AArch64 reports total guest
instructions by default. `QEMU_INSN_MATCHES` adds mnemonic counts when the
emulator build provides AArch64 disassembly.

## Microbenchmarks

The suite covers nine application kernels and the membership hotspots in
*Small-set matching on AArch64 and RISC-V*. All 34 cases run on both
architectures with the same inputs and result checks.
[SIG Vector #911 attachment](https://lists.riscv.org/g/sig-vector/attachment/911/0/index.html)

The NEON kernels use equality masks, table lookups for the JSON bitmap
classifiers, and rotated comparisons for full u16 intersection blocks.
The SVE2 kernels replicate each 128-bit key block across vector segments
for `MATCH` or `NMATCH`, predicate the final chunk, and store JSON masks
as packed predicates. The Stage 1 kernel retains the whitespace lookup,
and the string scanner produces separate quote and backslash masks.

| Workload | Benchmark names | Measured operation |
|---|---|---|
| Hugging Face Split | `tokenizer-split-{ascii,chinese,mixed}` | Exact eight-byte set from the proposal on synthetic ASCII, Chinese, and mixed UTF-8. The keys are space, TAB, LF, CR, comma, colon, quote, and backslash. |
| Sonic whitespace | `sonic-whitespace` | Find the first non-whitespace byte. Base RVV uses a masked unequal chain and `vfirst.m`. |
| Sonic decimal | `sonic-decimal` | Find the leading digit count, capped at 19, and convert the prefix with a shared accumulator. Base RVV uses an unsigned range check. |
| simdjson Stage 1 operators | `simdjson-stage1` | Emit packed operator and whitespace bitmaps. All Zvmatch variants replace the operator lookup and retain the whitespace lookup. |
| Kunpeng classifier | `simdjson-kunpeng-classifier` | Emit the same two bitmaps. The baseline uses two exact lookups and Zvmatch uses two packed key sets. |
| Kunpeng string scanner | `simdjson-kunpeng-strings` | Emit separate quote and backslash bitmaps. Plain RVV and mixed Zvmatch use two equality comparisons. The pure variants match two singleton sets. |
| Lemire classifier | `lemire-classifier` | Classify 1 MiB of synthetic ASCII and emit two bitmaps. The baseline uses high- and low-nibble tables. |
| Microsoft STL | `stl-first-of-*` | Find the first matching byte for 4, 7, and 11 keys and the first matching halfword for 6 keys. The first hit is halfway through each buffer. |
| Folly finders | `folly-first-of`, `folly-first-not-of` | Find the first quote or backslash and the first non-whitespace byte. |
| Folly hash tags | `folly-chm-tag-miss`, `folly-f14-tag-miss`, `folly-f14-candidate` | Check active tag slots and find a full-key match after rejecting two collisions. Plain RVV and mixed Zvmatch use `vmseq.vx`. The pure variants match a singleton set. |
| SimSIMD / NumKong | `simsimd-*` | Count intersections of sorted unique u16 sets. The suite includes the report’s four shapes and a partial-block case. |
| Arm multi-key search | `arm-any-miss`, `arm-any-1pct` | Return whether any of eight keys occurs in 65,536 bytes. Test no hit and approximately 1% hits. |

The tokenizer fixtures reproduce the key set and input categories used in the
proposal. Decoder, tokenizer, and hash-table cases time the named component
operation in isolation. [Tokenizer proposal](https://lists.riscv.org/g/sig-vector/topic/zvmatch_proposal_for_vector/120900225)

Once built, the suite can run all cases, list them, or time and profile one
case by name.

```sh
cmake --build build --target microbench
scripts/run-benchmarks.sh build --list
VLEN=256 scripts/run-benchmarks.sh build simdjson-stage1 1000
VLEN=128 scripts/count-instructions.sh build simdjson-stage1 1000
```

The `bench-*` executables accept `[WORKLOAD [ITERATIONS]]` or `--list`
directly. Use `all` to set the iteration count for the whole suite. The default
scales the iteration count by input size. Each row reports the input size,
iteration count, elapsed nanoseconds per call, and a result or checksum.
Input preparation, one warm-up call, and checksumming are outside the timed
loop. The QEMU script checks all variants in the build against the scalar
result. QEMU timings describe emulation, and its instruction plugin counts
the whole guest process, including setup and reporting.

## Current Validation

The 2026-12-08 validation used specification `c22343f957cc`, LLVM
`eff9f34c69bf`, and the QEMU implementation recorded in `4677534de5`.
The 34 microbenchmarks agree across all five implementations at VLEN 128,
256, 512, and 1024. At VLEN 128, instruction profiling confirms that
each pure variant executes its selected form in every case. The application
driver also passes both validation modes at all four VLENs.

The AArch64 validation used the same LLVM build and QEMU 10.2.2. NEON
and SVE2 match the RISC-V scalar results for all 34 microbenchmarks.
Both application validation modes pass, including SVE2 at every
128-bit increment from 128 to 2048 bits. With SVE disabled, the SVE2
binary raises SIGILL.

The final layout keeps each workload's keys and kernels under
`src/workloads/`; only the cross-workload SIMD helpers are in `src/common/`.
At VLEN=128 and 1000 iterations, total guest instruction counts are:

| Workload | RV scalar | RVV | Zvmatch | `.vx` only | `.vs` only | Arm scalar | NEON | SVE2 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| simdjson-stage1 | 70893781 | 5574982 | 4802095 | 4802111 | 4807139 | 55321037 | 10987589 | 5103708 |
| simsimd-1024x1024 | 26288506 | 9762454 | 5150842 | 10663327 | 5150811 | 24747707 | 8113015 | 4514357 |
| arm-any-miss | 1247230127 | 103301514 | 41822076 | 41821974 | 41804822 | 1706297900 | 127804846 | 29368476 |

The complete application run at VLEN=128 executes 3069141 instructions in
the RISC-V scalar build, 1944428 with plain RVV, and 1917531 with Zvmatch.
The AArch64 application totals are 3266846 for scalar, 2100432 for NEON,
and 1991824 for SVE2. These totals include guest startup, input setup, and
reporting, so they describe functional instruction counts rather than
hardware throughput.

## Historical Validation and Instruction Counts

These results were regenerated on 2026-10-30 from a fresh
`build-20261030-vs` directory using:

| Component | Validation snapshot |
|---|---|
| Zvmatch specification | `main-zvmatch` at `be8ddea03230206c477af2262b344fa9041a367f` |
| LLVM | Clang `24.0.0git`, `main-riscv-zvmatch` at `341fafa38fe07ba0c86ffddc13f0cf9cafcdb90f` plus local `.vs` updates; rebased onto upstream `0dc8e3c1e8e8` |
| QEMU | `11.0.93`, `master-zvmatch` at `6fc36e4fd34` plus local `.vs` updates |
| Linux runtime toolchain | `riscv64-unknown-linux-gnu-gcc` `15.2.1 20260319` and its sysroot |
| Application source | `main` at `1adf48513f2a145bed0651c3a039a0d7fd39f2b0` plus the application changes in this commit |
| Build | CMake Release, effective kernel optimization `-O2`, static linking, C11, `-Wall -Wextra -Werror` |
| ISA | Scalar `rv64gc`, RVV `rv64gcv`, Zvmatch `rv64gcv_zvmatch0p1`, `-menable-experimental-extensions` |
| Vector configuration | Query LMUL=4; VLEN 128, 256, 512, 1024; `.vs` keys loaded with LMUL=1 |

The driver disables loop and SLP vectorization with `-fno-vectorize` and
`-fno-slp-vectorize`. At validation time, LLVM and QEMU were built with local
changes implementing the fixed 128-bit `.vs` semantics. Those tested source
changes are now recorded in LLVM commit `07d206cdfc59` and QEMU commit
`e9828fcceacd`. The binary revision strings above identify their build-time
bases.

All 13 default runs passed (one scalar run plus three vector implementations
at four VLENs), as did all 13 separate short-input runs. The short-input mode
checks four kernels at 24 lengths per run, including count=0, count=1,
key-group and query-chunk boundaries, zero values, and output guards. Both
Zvmatch binaries failed with SIGILL (status 132) when `zvmatch=false`.

The default 4099-element workload produces identical checksums across scalar
C, ordinary RVV, Zvmatch, and Zvmatch `.vx only` for all eight kernels at
every tested VLEN:

```text
Tokenizer ASCII boundaries      9d8a7e813dfc7d14
Tokenizer Unicode whitespace    5eb4eb0d83e2bcea
CSV delimiter scan              0434eddb97af72fd
JSON classification             06737c4b315ab03c
HTTP delimiter scan             d245b891aa182d17
Database IN-list                28af85799169d04d
Image palette membership        58223d8054305944
Network port membership         4963f1c042fef028
```

At VLEN=128 and query LMUL=4, the default workload dynamically executes both
forms: `vmmatch.vs` for large sets and `vmmatch.vx` for packed small sets.
The separate `--short` validation runs are excluded from these counts.

The profiling script runs QEMU with an empty environment so guest startup
is independent of the host's environment variables. It profiles the complete
default process, including the runtime and validation driver. The scalar
reference executes 5433218 instructions. The vector measurements are:

| VLEN | Plain RVV total | Zvmatch total | `.vx only` total | Zvmatch `.vs` | Zvmatch `.vx` | `.vx only` `.vx` |
|---:|---:|---:|---:|---:|---:|---:|
| 128 | 3102117 | 3059002 | 3060261 | 1034 | 454 | 2199 |
| 256 | 3076503 | 3054803 | 3055351 | 522 | 230 | 1111 |
| 512 | 3063703 | 3052707 | 3052903 | 266 | 118 | 567 |
| 1024 | 3057303 | 3051659 | 3051679 | 138 | 62 | 295 |

The Zvmatch counts match the loop structure exactly. At VLEN=128, the four
`.vs` workloads execute 388 query chunks in total, using 1034 matches across
their key groups; CSV, three JSON classes, HTTP, and network ports execute 454 `.vx`
operations. The `.vx`-only binary performs 2199
`vmmatch.vx` operations: it splits the 38-byte tokenizer class into five
packs, the 25-entry Unicode whitespace into seven packs, the 12-value database
list into three packs, and the 16-byte palette into two packs.

At query LMUL=4, let `B=ceil(4099 / (VLEN / 2))` be the byte-query chunk
count and `H=ceil(4099 / (VLEN / 4))` the halfword-query chunk count. The
mixed binary executes `4*B + 6*H` `.vs` operations and `5*B + H` `.vx`
operations; the `.vx only` binary executes `12*B + 11*H` `.vx` operations.
These formulas agree with the plugin measurements at all four VLENs.

The instruction totals are functional profiling data under QEMU TCG, not a
hardware performance claim. End-to-end speedups require measurements on real
implementations with representative hit rates and surrounding parser costs.

To reproduce the historical validation and dynamic counts, use application
commit `d7568d6` with the toolchain builds listed in this section.

```sh
export BUILD_DIR=build-20261030-vs
VLENS="128 256 512 1024" ./run.sh
for vlen in 128 256 512 1024; do
  VLEN="$vlen" scripts/count-instructions.sh "$BUILD_DIR"
done
```

Use `llvm-objdump` from the same LLVM build to inspect the static loops:

```sh
for binary in run-rvv run-zvmatch run-zvmatch-vx; do
  llvm-objdump -d --no-show-raw-insn "$BUILD_DIR/$binary" \
    > "$BUILD_DIR/$binary.asm"
done
```

Count the path from each workload's query `vsetvli` through its next outer
loop back edge. In the ordinary RVV kernels with a variable-size key set,
expand the inner five-instruction loop for each key after the first. The
entry setup and final return are excluded as described above.

# Zvmatch Application Examples

Application kernels and microbenchmarks for Zvmatch 0.1, a draft RISC-V
extension for element-set matching. RISC-V builds provide scalar C, base
RVV, mixed Zvmatch, `.vx`-only, and `.vs`-only implementations. AArch64
builds provide scalar C, NEON, and SVE2 implementations of the same 34
cases. [SIG Vector #911 attachment](https://lists.riscv.org/g/sig-vector/attachment/911/0/index.html)

## Zvmatch Instruction Forms

Zvmatch requires `Zve32x` and `Zvl128b` and defines both instructions for
SEW=8 and SEW=16. Each active query element sets its mask bit when its bit
pattern equals any packed key. [Zvmatch 0.1 draft](https://github.com/wangpc-pp/riscv-isa-manual/blob/main-zvmatch/src/unpriv/zvmatch.adoc)

- `vmmatch.vx` reads `XLEN / SEW` packed keys from `rs1`: eight byte keys
  or four halfword keys on RV64.
- `vmmatch.vs` reads `128 / SEW` packed keys from bits 127:0 of one vector
  register: 16 byte keys or eight halfword keys, independent of query LMUL
  and VL.

Unused key slots repeat a valid key. Key arrays are padded to complete blocks
and stay invariant across query loops. On RV64, `.vx` blocks use one
potentially unaligned `ld`; `.vs` blocks use fixed-VL loads before the query
loop. Larger sets combine result masks with `vmor.mm`. Mixed builds use
`.vx` for static sets that fit in an integer register and `.vs` for larger
or runtime key sets.

| Binary | Base ISA | Membership implementation |
|---|---|---|
| `bench-scalar` | RVA23U64 | Plain C reference; RVV lowering and automatic vectorization disabled |
| `bench-rvv-lmulN` | RVA23U64 | RVV compares, ranges, and table lookups without Zvmatch |
| `bench-zvmatch-lmulN` | RVA23U64 + Zvmatch | Mixed per key block: `.vx` for a static XLEN block, `.vs` for a 128-bit or runtime block; a tail may use `.vx` after full `.vs` blocks |
| `bench-zvmatch-vx-lmulN` | RVA23U64 + Zvmatch | Every set split into XLEN-sized `.vx` blocks |
| `bench-zvmatch-vs-lmulN` | RVA23U64 + Zvmatch | Every set split into 128-bit `.vs` blocks |
| `bench-neon` | Armv8-A | NEON compares and table lookups |
| `bench-sve2` | Armv8.5-A + SVE2 | SVE2 `MATCH`/`NMATCH` and predicated bitmap stores |

The RISC-V build uses `-mno-strict-align`. A `.vx` block is loaded with
`__builtin_memcpy`, which Clang lowers to one potentially unaligned `ld`.
Callers therefore provide at least eight readable bytes per `.vx` block.
Unused bytes and halfwords repeat a valid key so they cannot introduce a new
match. This project targets implementations that support scalar misaligned
loads, as required by the RVA23U64 base profile.

## Build and Run

RISC-V uses the RVA23U64 application profile, Clang with Zvmatch intrinsics,
and QEMU with Zvmatch support. The scalar binary disables RVV lowering and
automatic vectorization but retains the same RVA23U64 base ISA.
[LLVM branch](https://github.com/wangpc-pp/llvm-project/tree/main-riscv-zvmatch) · [QEMU branch](https://github.com/wangpc-pp/qemu/tree/master-zvmatch)

```sh
export RISCV_CLANG=/path/to/clang
export RISCV_SYSROOT=/path/to/riscv/sysroot
export RISCV_GCC_TOOLCHAIN=/path/to/riscv/toolchain
export QEMU_RISCV64=/path/to/qemu-riscv64
./run.sh
```

AArch64 uses a Clang cross-toolchain and `qemu-aarch64`.

```sh
export AARCH64_CLANG=/path/to/clang
export AARCH64_SYSROOT=/path/to/aarch64/sysroot
export AARCH64_GCC_TOOLCHAIN=/path/to/aarch64/toolchain
export QEMU_AARCH64=/path/to/qemu-aarch64
cmake -S . -B build-aarch64 -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake
cmake --build build-aarch64 --target check microbench --parallel
```

Static linking is the default. Set `-DZVMATCH_APPLICATIONS_STATIC_LINK=OFF`
at configure time to use shared libraries. The GCC toolchain variables
supply the linker and runtime when needed.

RISC-V builds `N=1,2,4,8` variants for every RVV/Zvmatch mode. `LMUL`
selects one variant for timing and profiling and defaults to 8; `LMULS`
selects the variants used by `check` and defaults to all four. `bench-*`
accepts `--list`, `--check`, or `[WORKLOAD [ITERATIONS]]`. Use `all` for
the full suite. `VLEN` selects the vector width in bits and defaults to 128.

```sh
scripts/run-benchmarks.sh build --list
LMUL=4 VLEN=256 scripts/run-benchmarks.sh build simdjson-stage1 1000
export QEMU_INSN_PLUGIN=/path/to/libinsn.so
scripts/count-instructions.sh build simdjson-stage1 1000
```

Use the `libinsn.so` built for the selected QEMU. In the RISC-V QEMU build,
`ninja -C /path/to/qemu/build tests/tcg/plugins/libinsn.so` builds the plugin.

## Workloads and Instruction Counts

The table reports LMUL=8 average guest instructions per timed iteration at
VLEN=128.
One iteration calls the kernel on the full fixture. Subtract the instruction
count for one iteration from the count for `1+K` iterations, divide by `K`,
and round to the nearest integer. This estimates the loop cost including
dispatch and amortizes startup, fixture setup, and reporting. The mixed
Zvmatch build chooses the instruction form per workload. The `.vx` and
`.vs` columns force the corresponding form.

| Case | Elements | RV scalar | RVV | Zvmatch | `.vx` | `.vs` | Arm scalar | NEON | SVE2 | Operation / mixed form |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `tokenizer-ascii` | 65539 | 10165057 | 100577 | 6704 | 8761 | 6708 | 11951640 | 1098080 | 49214 | Classify 38 u8 keys (`2×.vs + .vx`) |
| `tokenizer-unicode` | 65539 | 777155 | 82067 | 15409 | 21564 | 15408 | 908209 | 237705 | 114728 | Classify 25 u16 keys (`3×.vs + .vx`) |
| `tokenizer-split-ascii` | 65539 | 642308 | 12338 | 4641 | 4642 | 4643 | 691975 | 82034 | 32810 | Classify 8 u8 delimiters (`.vx`), ASCII fixture |
| `tokenizer-split-chinese` | 65539 | 654641 | 12338 | 4641 | 4643 | 4644 | 719406 | 82038 | 32814 | Classify 8 u8 delimiters (`.vx`), Chinese fixture |
| `tokenizer-split-mixed` | 65539 | 647076 | 12337 | 4642 | 4642 | 4643 | 701885 | 82033 | 32810 | Classify 8 u8 delimiters (`.vx`), mixed UTF-8 fixture |
| `csv` | 65539 | 655415 | 8231 | 4641 | 4642 | 4643 | 655412 | 53347 | 32808 | Classify comma, CR, LF, and quote (`.vx`) |
| `json` | 65539 | 983108 | 17472 | 12864 | 12864 | 12868 | 961773 | 188531 | 57409 | Emit 6/4/2-key byte classes (`3×.vx`) |
| `http` | 65539 | 655414 | 12338 | 4641 | 4642 | 4643 | 655412 | 77936 | 32810 | Classify 8 u8 header separators (`.vx`) |
| `database-in` | 65539 | 840460 | 32834 | 11305 | 13355 | 11305 | 1098724 | 229506 | 81961 | Classify 12 u16 keys (`.vs + .vx`) |
| `image-palette` | 65539 | 917577 | 20563 | 4645 | 5670 | 4644 | 655420 | 151703 | 32801 | Classify 16 u8 palette keys (`.vs`) |
| `network-ports` | 65539 | 716320 | 16425 | 9251 | 9250 | 9251 | 778899 | 106596 | 65570 | Classify 4 u16 ports (`.vx`) |
| `sonic-whitespace` | 65539 | 229403 | 4126 | 2842 | 2842 | 2844 | 262170 | 55362 | 14367 | Find first byte outside 4-key whitespace set (`.vx`) |
| `sonic-decimal` | 21 | 233 | 134 | 137 | 138 | 137 | 249 | 194 | 140 | Find first non-digit in 10-key set (`.vs`), then parse |
| `simdjson-stage1` | 65539 | 1002578 | 18015 | 8253 | 8250 | 9288 | 881187 | 172142 | 77944 | 6-key structural `.vx` plus RVV whitespace lookup |
| `simdjson-kunpeng-classifier` | 65539 | 1002583 | 18016 | 7225 | 7224 | 7227 | 881193 | 172138 | 69750 | Emit structural/whitespace bitmaps (`2×.vx`) |
| `simdjson-kunpeng-strings` | 65539 | 933978 | 7223 | 7229 | 7228 | 7227 | 622657 | 151647 | 65635 | Emit quote/backslash bitmaps (`2×.vx`) |
| `lemire-classifier` | 1048576 | 16237674 | 213046 | 114725 | 114724 | 114728 | 14592784 | 2818083 | 1114166 | Replace two nibble classes with `2×.vx` |
| `stl-first-of-4x14` | 14 | 220 | 54 | 28 | 32 | 28 | 220 | 99 | 75 | Find first of 4 runtime u8 keys (`.vs`) |
| `stl-first-of-4x204` | 204 | 2690 | 54 | 28 | 32 | 28 | 2690 | 337 | 117 | Find first of 4 runtime u8 keys (`.vs`) |
| `stl-first-of-7x6112` | 6112 | 125350 | 1269 | 259 | 286 | 259 | 125349 | 10987 | 1412 | Find first of 7 runtime u8 keys (`.vs`) |
| `stl-first-of-11x2022` | 2022 | 61744 | 628 | 98 | 134 | 98 | 61744 | 4971 | 516 | Find first of 11 runtime u8 keys (`.vs`) |
| `stl-first-of-u16` | 255 | 4620 | 112 | 38 | 50 | 38 | 4620 | 923 | 170 | Find first of 6 runtime u16 keys (`.vs`) |
| `folly-first-of` | 65539 | 196633 | 3099 | 2585 | 2585 | 2587 | 262170 | 47164 | 14368 | Find first quote or backslash (`.vx`) |
| `folly-first-not-of` | 65539 | 229403 | 4126 | 2842 | 2842 | 2844 | 262170 | 55362 | 14367 | Find first byte outside 4-key whitespace set (`.vx`) |
| `folly-chm-tag-miss` | 16 | 95 | 19 | 21 | 24 | 21 | 112 | 43 | 17 | Search runtime singleton tag (`.vs`), miss |
| `folly-f14-tag-miss` | 14 | 85 | 19 | 21 | 24 | 21 | 100 | 78 | 17 | Search runtime singleton tag (`.vs`), miss |
| `folly-f14-candidate` | 12 | 86 | 35 | 38 | 40 | 38 | 92 | 109 | 48 | Search runtime tag (`.vs`), then verify full key |
| `simsimd-128x128` | 128 | 3836 | 1540 | 868 | 941 | 868 | 4099 | 1363 | 904 | Sorted u16 intersection using runtime 8-key `.vs` blocks |
| `simsimd-128x1024` | 128 | 17097 | 9971 | 4595 | 5116 | 4595 | 18243 | 8352 | 4757 | Sorted u16 intersection using runtime 8-key `.vs` blocks |
| `simsimd-1024x1024` | 1024 | 23052 | 9611 | 4235 | 4756 | 4235 | 24595 | 7977 | 4382 | Sorted u16 intersection using runtime 8-key `.vs` blocks |
| `simsimd-1024x8192` | 1024 | 123567 | 79859 | 36851 | 40956 | 36851 | 131811 | 66704 | 38021 | Sorted u16 intersection using runtime 8-key `.vs` blocks |
| `simsimd-partial-block` | 129 | 16962 | 9845 | 4553 | 5066 | 4553 | 18099 | 8279 | 4714 | Sorted u16 intersection with partial `.vs` block |
| `arm-any-miss` | 65536 | 1245211 | 16409 | 5146 | 5144 | 5144 | 1703958 | 127044 | 28704 | Any of 8 u8 keys (`.vx`), no hit |
| `arm-any-1pct` | 65536 | 1910 | 51 | 30 | 30 | 31 | 2606 | 279 | 76 | Any of 8 u8 keys (`.vx`), about 1% hits |

See [TOKENIZERS.md](TOKENIZERS.md) for the tokenizer analysis.
General text and bitmap fixtures use 65539 elements, preserving long loops
and an odd tail at VLEN=1024 and LMUL=8. Lemire remains 1 MiB; cases whose
names or algorithms define a fixed shape retain that shape. Each case keeps
its fixture and plain C reference under
`src/workloads/*/bench/` alongside the workload's kernel and keys.
`src/bench/` hosts the runner, and `src/common/` holds shared kernel helpers.

## Validation

`bench-* --check` compares each case with its plain C reference at boundary
lengths and at full size. For output buffers it compares digests over the
whole allocation, including the bytes after the active output. The
`microbench` target times each case and checks result digests against scalar.

All 34 cases passed for LMUL 1, 2, 4, and 8 at RISC-V VLEN 128, 256, 512,
and 1024, and at all 16 SVE widths from 128 to 2048 bits. The `check` target
uses `LMULS` and `VLENS` to select the RISC-V matrix. AArch64 uses `VLENS`. It also checks that disabling Zvmatch or SVE raises
SIGILL in binaries that require the feature.

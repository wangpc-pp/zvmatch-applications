# Zvmatch Application Examples

Application kernels and microbenchmarks for Zvmatch 0.1, a draft RISC-V
extension for element-set matching. RISC-V builds provide scalar C, base
RVV, mixed Zvmatch, `.vx`-only, and `.vs`-only implementations. AArch64
builds provide scalar C, NEON, and SVE2 implementations of the same 34
cases. [SIG Vector #911 attachment](https://lists.riscv.org/g/sig-vector/attachment/911/0/index.html)

## Workloads

Every case has a fixed example or a deterministic randomized input. The
membership hotspots come from *Small-set matching on AArch64 and RISC-V*.
See `TOKENIZERS.md` for the tokenizer analysis.

| Case | Elements | Operation |
|---|---:|---|
| `tokenizer-ascii` | 4099 | 38 punctuation/whitespace bytes |
| `tokenizer-unicode` | 4099 | 25 BMP whitespace code points |
| `tokenizer-split-ascii` | 4099 | 8 split delimiters on ASCII text |
| `tokenizer-split-chinese` | 4099 | 8 split delimiters on Chinese text |
| `tokenizer-split-mixed` | 4099 | 8 split delimiters on mixed UTF-8 |
| `csv` | 4099 | comma, CR, LF, quote |
| `json` | 4099 | structural, whitespace, quote/escape classes |
| `http` | 4099 | 8 header separators |
| `database-in` | 4099 | 12-value `IN` list |
| `image-palette` | 4099 | 16 palette bytes |
| `network-ports` | 4099 | 4 ports |
| `sonic-whitespace` | 257 | first non-whitespace byte |
| `sonic-decimal` | 21 | leading digit run, up to 19 digits |
| `simdjson-stage1` | 4099 | operator and whitespace bitmaps |
| `simdjson-kunpeng-classifier` | 4099 | same bitmaps with two exact lookups |
| `simdjson-kunpeng-strings` | 4099 | quote and backslash bitmaps |
| `lemire-classifier` | 1048576 | nibble-table classifier over 1 MiB |
| `stl-first-of-4x14` | 14 | first of 4 byte keys |
| `stl-first-of-4x204` | 204 | first of 4 byte keys, 204-byte buffer |
| `stl-first-of-7x6112` | 6112 | first of 7 byte keys |
| `stl-first-of-11x2022` | 2022 | first of 11 byte keys |
| `stl-first-of-u16` | 255 | first of 6 halfword keys |
| `folly-first-of` | 129 | first quote or backslash |
| `folly-first-not-of` | 129 | first non-whitespace byte |
| `folly-chm-tag-miss` | 16 | CHM tag miss |
| `folly-f14-tag-miss` | 14 | F14 tag miss |
| `folly-f14-candidate` | 12 | F14 collision then full-key check |
| `simsimd-128x128` | 128 | sorted u16 intersection |
| `simsimd-128x1024` | 128 | sorted u16 intersection |
| `simsimd-1024x1024` | 1024 | sorted u16 intersection |
| `simsimd-1024x8192` | 1024 | sorted u16 intersection |
| `simsimd-partial-block` | 129 | intersection with a partial block |
| `arm-any-miss` | 65536 | 8-key any-of, no hit |
| `arm-any-1pct` | 65536 | 8-key any-of, about 1% hits |

CSV reports delimiter candidates; a parser must still track quote state.
The JSON kernel returns structural, whitespace, and quote/escape classes
without quote-state propagation.

## Zvmatch Instruction Forms

Zvmatch requires `Zve32x` and `Zvl128b` and defines both instructions for
SEW=8 and SEW=16. Each active query element sets its mask bit when its bit
pattern equals any packed key. [Zvmatch 0.1 draft](https://github.com/wangpc-pp/riscv-isa-manual/blob/main-zvmatch/src/unpriv/zvmatch.adoc)

- `vmmatch.vx` reads `XLEN / SEW` packed keys from `rs1`: eight byte keys
  or four halfword keys on RV64.
- `vmmatch.vs` reads `128 / SEW` packed keys from bits 127:0 of one vector
  register: 16 byte keys or eight halfword keys, independent of query LMUL
  and VL.

Unused key slots repeat a valid key, empty sets are handled separately, and
larger sets combine multiple matches with `vmor.mm`. Queries use LMUL=4 and
`.vs` key blocks use LMUL=1.

| Workload | `.vs` key blocks | Match and mask-OR operations per query chunk |
|---|---:|---|
| Tokenizer ASCII boundaries | 3 | 3 matches + 2 ORs |
| Tokenizer Unicode whitespace | 4 | 4 matches + 3 ORs |
| Database `IN`-list | 2 | 2 matches + 1 OR |
| Image palette membership | 1 | 1 match |

## Build and Run

Proof-of-concept software:

- Specification: <https://github.com/wangpc-pp/riscv-isa-manual/tree/main-zvmatch>
- LLVM: <https://github.com/wangpc-pp/llvm-project/tree/main-riscv-zvmatch>
- QEMU: <https://github.com/wangpc-pp/qemu/tree/master-zvmatch>

| Variable | Description |
|---|---|
| `RISCV_CLANG` | Clang executable with Zvmatch intrinsic support |
| `RISCV_SYSROOT` | RISC-V Linux sysroot |
| `RISCV_GCC_TOOLCHAIN` | GCC toolchain root for runtime objects and libraries |
| `QEMU_RISCV64` | `qemu-riscv64` with Zvmatch support |
| `AARCH64_CLANG`, `AARCH64_SYSROOT` | Clang and sysroot for AArch64 builds |
| `AARCH64_GCC_TOOLCHAIN` | Optional GCC toolchain for the AArch64 linker |
| `QEMU_AARCH64` | `qemu-aarch64` |
| `QEMU_INSN_PLUGIN` | `libinsn.so` built for the selected QEMU |
| `VLEN` | Microbenchmark and profiling width in bits, default 128 |
| `VLENS` | Space-separated validation widths in bits |

RISC-V:

```sh
export RISCV_CLANG=/path/to/clang
export RISCV_SYSROOT=/path/to/riscv/sysroot
export RISCV_GCC_TOOLCHAIN=/path/to/riscv/toolchain
export QEMU_RISCV64=/path/to/qemu-riscv64

./run.sh
scripts/count-instructions.sh build
```

AArch64:

```sh
export AARCH64_CLANG=/path/to/clang
export AARCH64_SYSROOT=/path/to/aarch64/sysroot
export AARCH64_GCC_TOOLCHAIN=/path/to/aarch64/toolchain
export QEMU_AARCH64=/path/to/qemu-aarch64

cmake -S . -B build-aarch64 \
  -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-toolchain.cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-aarch64 --parallel
cmake --build build-aarch64 --target check microbench
```

Static linking is enabled by default; disable it with
`-DZVMATCH_APPLICATIONS_STATIC_LINK=OFF`. The `check` target runs
`bench-* --check` for every variant. RISC-V checks plain RVV and the
three Zvmatch binaries at VLEN 128, 256, 512, and 1024. AArch64 checks
NEON once and SVE2 at every 128-bit width from 128 to 2048. Each build
also checks that the extension-gated binaries raise SIGILL when the
feature is disabled.

The QEMU instruction plugin builds with:

```sh
ninja -C /path/to/qemu/build tests/tcg/plugins/libinsn.so
export QEMU_INSN_PLUGIN=/path/to/qemu/build/tests/tcg/plugins/libinsn.so
```

## Project Layout

- `src/workloads/*/kernel.c`: scalar, RVV, Zvmatch, NEON, and SVE2 kernels;
- `src/workloads/*/keys.h`: each workload's key set;
- `src/workloads/*/bench/`: one source per CLI case, with its input and
  plain C reference;
- `src/bench/`: benchmark driver, shared reference helpers, and case registry;
- `src/common/`: shared kernel interfaces and SIMD helpers;
- `cmake/*-toolchain.cmake`: RISC-V and AArch64 cross-compilation;
- `scripts/`: execution, result comparison, and instruction profiling.

The benchmark driver and the case files are compiled with loop and SLP
vectorization disabled, so the counted instructions come from the explicit
workload kernels.

## Instruction Counts

Average guest instructions per timed-loop iteration at VLEN=128. Each
value comes from runs with 1 and 1+K iterations, where K is chosen per
case to keep the difference above startup noise, so startup, input
preparation, and reporting cancel out. The counts describe QEMU TCG
execution rather than hardware throughput.

| Case | Elem | RV scalar | RVV | Zvmatch | `.vx` | `.vs` | Arm scalar | NEON | SVE2 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `tokenizer-ascii` | 4099 | 635920 | 12766 | 880 | 1141 | 880 | 747687 | 68950 | 3126 |
| `tokenizer-unicode` | 4099 | 48265 | 7674 | 2096 | 2875 | 2096 | 56827 | 14981 | 7211 |
| `tokenizer-split-ascii` | 4099 | 41316 | 1584 | 608 | 608 | 613 | 43300 | 5222 | 2081 |
| `tokenizer-split-chinese` | 4099 | 41015 | 1584 | 608 | 608 | 613 | 45014 | 5222 | 2081 |
| `tokenizer-split-mixed` | 4099 | 41237 | 1584 | 608 | 608 | 613 | 43918 | 5222 | 2081 |
| `csv` | 4099 | 41014 | 1061 | 608 | 608 | 613 | 41010 | 3415 | 2085 |
| `json` | 4099 | 66278 | 2239 | 1002 | 1003 | 1017 | 60175 | 11887 | 3646 |
| `http` | 4099 | 41013 | 1584 | 608 | 608 | 613 | 41010 | 4965 | 2081 |
| `database-in` | 4099 | 52614 | 4290 | 1578 | 1833 | 1578 | 68736 | 14458 | 5160 |
| `image-palette` | 4099 | 55354 | 2642 | 610 | 740 | 610 | 41010 | 9610 | 2077 |
| `network-ports` | 4099 | 45003 | 2216 | 1313 | 1313 | 1318 | 48729 | 6745 | 4128 |
| `sonic-whitespace` | 257 | 1043 | 130 | 113 | 113 | 118 | 1041 | 281 | 86 |
| `sonic-decimal` | 21 | 267 | 183 | 189 | 188 | 189 | 248 | 193 | 139 |
| `simdjson-stage1` | 4099 | 70688 | 5439 | 4667 | 4667 | 4672 | 55146 | 10856 | 4978 |
| `simdjson-kunpeng-classifier` | 4099 | 70688 | 5439 | 4151 | 4151 | 4161 | 55145 | 10857 | 4470 |
| `simdjson-kunpeng-strings` | 4099 | 59988 | 4149 | 4149 | 4155 | 4152 | 38975 | 9564 | 4191 |
| `lemire-classifier` | 1048576 | 17893854 | 1441889 | 1048625 | 1048666 | 1048652 | 14592824 | 2752595 | 1114240 |
| `stl-first-of-4x14` | 14 | 219 | 50 | 81 | 79 | 34 | 219 | 98 | 69 |
| `stl-first-of-4x204` | 204 | 2689 | 236 | 147 | 145 | 94 | 2689 | 336 | 111 |
| `stl-first-of-7x6112` | 6112 | 125351 | 8853 | 2184 | 2182 | 1946 | 125348 | 10987 | 1407 |
| `stl-first-of-11x2022` | 2022 | 61743 | 4243 | 795 | 1014 | 664 | 61743 | 4970 | 512 |
| `stl-first-of-u16` | 255 | 4747 | 692 | 235 | 304 | 200 | 4619 | 922 | 169 |
| `folly-first-of` | 129 | 402 | 74 | 64 | 64 | 69 | 529 | 151 | 59 |
| `folly-first-not-of` | 129 | 531 | 78 | 69 | 69 | 74 | 529 | 173 | 58 |
| `folly-chm-tag-miss` | 16 | 94 | 16 | 16 | 21 | 18 | 111 | 41 | 16 |
| `folly-f14-tag-miss` | 14 | 84 | 16 | 16 | 21 | 18 | 99 | 73 | 16 |
| `folly-f14-candidate` | 12 | 85 | 37 | 37 | 42 | 39 | 90 | 103 | 46 |
| `simsimd-128x128` | 128 | 4344 | 1618 | 1028 | 1734 | 1028 | 4098 | 1362 | 903 |
| `simsimd-128x1024` | 128 | 19373 | 9936 | 5314 | 10836 | 5314 | 18243 | 8351 | 4757 |
| `simsimd-1024x1024` | 1024 | 26122 | 9614 | 5007 | 10514 | 5007 | 24595 | 7976 | 4382 |
| `simsimd-1024x8192` | 1024 | 140043 | 79606 | 42614 | 86776 | 42614 | 131816 | 66707 | 38024 |
| `simsimd-partial-block` | 129 | 19221 | 9818 | 5267 | 10704 | 5267 | 18098 | 8279 | 4713 |
| `arm-any-miss` | 65536 | 1245184 | 102421 | 41008 | 41006 | 40989 | 1703963 | 127068 | 28729 |
| `arm-any-1pct` | 65536 | 1897 | 190 | 107 | 107 | 94 | 2606 | 286 | 85 |

`Zvmatch` is the mixed build that selects `.vs` or `.vx` per key-set size;
the next two columns force one form. AArch64 QEMU exposes total counts
only because that build does not give the plugin AArch64 disassembly.

## Validation

Validation used the Zvmatch 0.1 draft, the local LLVM build with Zvmatch
intrinsics, and the local QEMU build with Zvmatch support.

`bench-* --check` runs each case at the boundary lengths 0, 1, 3, 7, 8, 9,
and so on up to the case's element count. Before each run it fills the
output buffers with `0xa5`, then compares the result and the whole output
buffer against the case's `reference` function, a plain C implementation
next to the case. A length is capped at the case's element count because
some kernels handle a single vector block by contract.

All 34 cases pass in the five RISC-V variants at VLEN 128, 256, 512, and
1024 and in the three AArch64 variants at every 128-bit SVE width from 128
to 2048. The timed results also agree across variants at every width.
Zvmatch binaries raise SIGILL with `zvmatch=false`; the SVE2 binary raises
SIGILL with `sve=off`.

To reproduce one case:

```sh
cmake --build build --target microbench
scripts/run-benchmarks.sh build --list
VLEN=256 scripts/run-benchmarks.sh build simdjson-stage1 1000
VLEN=128 scripts/count-instructions.sh build simdjson-stage1 1000
```

`bench-*` accepts `[WORKLOAD [ITERATIONS]]`, `--list`, or `--check`.
Without an iteration count it processes about one million elements per
case, with a minimum of four iterations. Input preparation, one warm-up
call, and checksumming stay outside the timed loop.

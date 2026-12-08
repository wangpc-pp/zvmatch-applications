# Zvmatch Application Examples

Application kernels and microbenchmarks for Zvmatch 0.1, a draft RISC-V
extension for element-set matching. RISC-V builds provide scalar C, base
RVV, mixed Zvmatch, `.vx`-only, and `.vs`-only implementations. AArch64
builds provide scalar C, NEON, and SVE2 implementations of the same 34
cases. [SIG Vector #911 attachment](https://lists.riscv.org/g/sig-vector/attachment/911/0/index.html)

## Workloads

The nine application kernels use 4099 elements with fixed examples and
deterministic randomized inputs. The remaining cases are microbenchmarks
from the membership hotspots in *Small-set matching on AArch64 and RISC-V*.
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
pattern equals any packed key. [Zvmatch 0.1 draft, c22343f](https://github.com/wangpc-pp/riscv-isa-manual/blob/c22343f957cca709a3cf09f11c76a3008c4febf2/src/unpriv/zvmatch.adoc)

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
cmake --build build-aarch64 --target run microbench
```

Static linking is enabled by default; disable it with
`-DZVMATCH_APPLICATIONS_STATIC_LINK=OFF`. The `run` target checks default
and `--short` validation for every variant. RISC-V runs plain RVV and the
three Zvmatch binaries at VLEN 128, 256, 512, and 1024. AArch64 runs NEON
once and SVE2 at every 128-bit width from 128 to 2048. Each build also
checks that the extension-gated binaries raise SIGILL when the feature is
disabled.

The QEMU instruction plugin builds with:

```sh
ninja -C /path/to/qemu/build tests/tcg/plugins/libinsn.so
export QEMU_INSN_PLUGIN=/path/to/qemu/build/tests/tcg/plugins/libinsn.so
```

## Project Layout

- `src/workloads/*/kernel.c`: scalar, RVV, Zvmatch, NEON, and SVE2 kernels;
- `src/workloads/*/keys.h`: each workload's key set;
- `src/workloads/*/bench/`: one microbenchmark source per CLI case;
- `src/bench/`: benchmark driver, fixtures, and case registry;
- `src/run.c`: application validation and short-input tests;
- `src/common/`: shared kernel interfaces and SIMD helpers;
- `cmake/*-toolchain.cmake`: RISC-V and AArch64 cross-compilation;
- `scripts/`: execution, result comparison, and instruction profiling.

`src/run.c` and the benchmark driver are compiled with loop and SLP
vectorization disabled, so the counted instructions come from the explicit
workload kernels.

## Instruction Counts

These are total guest instruction counts at VLEN=128 with the default
iteration count. They include startup, input preparation, and reporting,
and describe QEMU TCG execution rather than hardware throughput.

| Case | Elem | Iters | RV scalar | RVV | Zvmatch | `.vx` | `.vs` | Arm scalar | NEON | SVE2 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `tokenizer-ascii` | 4099 | 255 | 162945974 | 3413433 | 370476 | 436658 | 370347 | 191543298 | 17787361 | 936084 |
| `tokenizer-unicode` | 4099 | 255 | 12574225 | 2182142 | 754136 | 953525 | 754044 | 14735592 | 4023031 | 2034169 |
| `tokenizer-split-ascii` | 4099 | 255 | 10725093 | 550634 | 300614 | 300579 | 301859 | 11221300 | 1472788 | 668659 |
| `tokenizer-split-chinese` | 4099 | 255 | 10648476 | 550681 | 300662 | 300671 | 301917 | 11659601 | 1473292 | 669163 |
| `tokenizer-split-mixed` | 4099 | 255 | 10706944 | 551306 | 301290 | 301329 | 302575 | 11380103 | 1473394 | 669206 |
| `csv` | 4099 | 255 | 10649515 | 417660 | 301654 | 301599 | 302916 | 10635130 | 1010720 | 670351 |
| `json` | 4099 | 255 | 17117770 | 719293 | 402836 | 402713 | 406402 | 15541521 | 3179693 | 1069994 |
| `http` | 4099 | 255 | 10648381 | 550982 | 300898 | 300904 | 302214 | 10634523 | 1406958 | 668686 |
| `database-in` | 4099 | 255 | 13682301 | 1310719 | 616542 | 681872 | 616520 | 17788499 | 3892335 | 1512019 |
| `image-palette` | 4099 | 255 | 14351940 | 857025 | 336904 | 370150 | 336947 | 10658554 | 2619733 | 691371 |
| `network-ports` | 4099 | 255 | 11734040 | 779963 | 548699 | 548701 | 549913 | 12666906 | 1918628 | 1248713 |
| `sonic-whitespace` | 257 | 4080 | 4382188 | 655399 | 586058 | 586060 | 606435 | 4364041 | 1262570 | 466807 |
| `sonic-decimal` | 21 | 49932 | 13456062 | 9260780 | 9560339 | 9510453 | 9560349 | 12498137 | 9751294 | 7054950 |
| `simdjson-stage1` | 4099 | 255 | 18231075 | 1522675 | 1325018 | 1324987 | 1326334 | 14237836 | 2900076 | 1395380 |
| `simdjson-kunpeng-classifier` | 4099 | 255 | 18231055 | 1522756 | 1192997 | 1193025 | 1195294 | 14237802 | 2899594 | 1264553 |
| `simdjson-kunpeng-strings` | 4099 | 255 | 15491543 | 1192509 | 1192485 | 1193922 | 1193354 | 10098134 | 2569079 | 1193628 |
| `lemire-classifier` | 1048576 | 4 | 107550376 | 25289647 | 23323593 | 23323460 | 23323564 | 85661348 | 26460149 | 18268146 |
| `stl-first-of-4x14` | 14 | 74898 | 16526875 | 3867929 | 6189827 | 6040001 | 2669479 | 16517081 | 7454192 | 5282123 |
| `stl-first-of-4x204` | 204 | 5140 | 13949381 | 1337372 | 879859 | 869556 | 607334 | 13939632 | 1842616 | 685893 |
| `stl-first-of-7x6112` | 6112 | 171 | 21715195 | 1676731 | 529597 | 529191 | 488589 | 21705050 | 2034614 | 386885 |
| `stl-first-of-11x2022` | 2022 | 518 | 32179407 | 2335576 | 546086 | 659710 | 477992 | 32169497 | 2704018 | 390230 |
| `stl-first-of-u16` | 255 | 4112 | 19649493 | 2970267 | 1090656 | 1374505 | 946602 | 19113367 | 3907658 | 810571 |
| `folly-first-of` | 129 | 8128 | 3392605 | 724804 | 643536 | 643499 | 684144 | 4414511 | 1341801 | 593916 |
| `folly-first-not-of` | 129 | 8128 | 4441425 | 758115 | 684845 | 684882 | 725460 | 4415396 | 1521240 | 586402 |
| `folly-chm-tag-miss` | 16 | 65536 | 6284427 | 1171614 | 1171546 | 1499227 | 1302653 | 7388801 | 2800936 | 1162681 |
| `folly-f14-tag-miss` | 14 | 74898 | 6415460 | 1321382 | 1321388 | 1695794 | 1471121 | 7529184 | 5581742 | 1312446 |
| `folly-f14-candidate` | 12 | 87381 | 7551449 | 3356162 | 3356155 | 3793000 | 3530827 | 7978589 | 9114446 | 4133763 |
| `simsimd-128x128` | 128 | 8192 | 35716244 | 13381047 | 8547052 | 14331312 | 8547054 | 33690762 | 11275023 | 7514422 |
| `simsimd-128x1024` | 128 | 8192 | 158853554 | 81535279 | 43667128 | 88908880 | 43667198 | 149577442 | 68540675 | 39086842 |
| `simsimd-1024x1024` | 1024 | 1024 | 26914897 | 9993062 | 5270819 | 10915503 | 5270892 | 25337716 | 8304252 | 4619408 |
| `simsimd-1024x8192` | 1024 | 1024 | 143714765 | 81763689 | 43848974 | 89114997 | 43848903 | 135270148 | 68535376 | 39135333 |
| `simsimd-partial-block` | 129 | 8128 | 156371486 | 79941402 | 42946356 | 87143664 | 42946301 | 147240873 | 67421874 | 38433897 |
| `arm-any-miss` | 65536 | 16 | 21948286 | 2520074 | 1475778 | 1475725 | 1475316 | 29605977 | 2798379 | 1126496 |
| `arm-any-1pct` | 65536 | 16 | 1268554 | 1238689 | 1237307 | 1237160 | 1236903 | 1009809 | 970054 | 966725 |

`Zvmatch` is the mixed build that selects `.vs` or `.vx` per key-set size;
the next two columns force one form. AArch64 QEMU reports totals only
because that build does not provide AArch64 disassembly to the plugin.

## Validation

The 2026-12-08 validation used specification `c22343f957cc`, LLVM
`eff9f34c69bf`, and the QEMU implementation recorded in `4677534de5`.
All 34 microbenchmarks agree across the five RISC-V variants at VLEN 128,
256, 512, and 1024, and across the three AArch64 variants at every 128-bit
SVE width from 128 to 2048. Both application validation modes pass at
every width. Zvmatch binaries raise SIGILL with `zvmatch=false`; the SVE2
binary raises SIGILL with `sve=off`.

To reproduce one case:

```sh
cmake --build build --target microbench
scripts/run-benchmarks.sh build --list
VLEN=256 scripts/run-benchmarks.sh build simdjson-stage1 1000
VLEN=128 scripts/count-instructions.sh build simdjson-stage1 1000
```

`bench-*` accepts `[WORKLOAD [ITERATIONS]]` or `--list`. Without an
iteration count it processes about one million elements per case, with a
minimum of four iterations. Input preparation, one warm-up call, and
checksumming stay outside the timed loop.

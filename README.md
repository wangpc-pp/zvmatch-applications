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

Unused key slots repeat a valid key. For larger sets, kernels combine the
result masks with `vmor.mm`. The membership classifiers use LMUL=4 for
queries and LMUL=1 for `.vs` key blocks.

## Build and Run

RISC-V uses Clang with Zvmatch intrinsics and QEMU with Zvmatch support.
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

`bench-*` accepts `--list`, `--check`, or `[WORKLOAD [ITERATIONS]]`. Use
`all` for the full suite. `VLEN` selects the benchmark and profiling width
in bits and defaults to 128. Use the build directory for your architecture.

```sh
scripts/run-benchmarks.sh build --list
VLEN=256 scripts/run-benchmarks.sh build simdjson-stage1 1000
export QEMU_INSN_PLUGIN=/path/to/libinsn.so
scripts/count-instructions.sh build simdjson-stage1 1000
```

Use the `libinsn.so` built for the selected QEMU. In the RISC-V QEMU build,
`ninja -C /path/to/qemu/build tests/tcg/plugins/libinsn.so` builds the plugin.

## Workloads and Instruction Counts

The table reports average guest instructions per timed iteration at VLEN=128.
One iteration calls the kernel on the full fixture. Subtract the instruction
count for one iteration from the count for `1+K` iterations, divide by `K`,
and round to the nearest integer. This estimates the loop cost including
dispatch and amortizes startup, fixture setup, and reporting. The mixed
Zvmatch build chooses the instruction form per workload. The `.vx` and
`.vs` columns force the corresponding form.

| Case | Elements | RV scalar | RVV | Zvmatch | `.vx` | `.vs` | Arm scalar | NEON | SVE2 | Operation |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| `tokenizer-ascii` | 4099 | 635920 | 12764 | 880 | 1138 | 879 | 747684 | 68954 | 3124 | 38 punctuation/whitespace bytes |
| `tokenizer-unicode` | 4099 | 48264 | 7673 | 2095 | 2874 | 2095 | 56826 | 14988 | 7212 | 25 BMP whitespace code points |
| `tokenizer-split-ascii` | 4099 | 41316 | 1584 | 608 | 608 | 613 | 43301 | 5232 | 2089 | 8 split delimiters on ASCII text |
| `tokenizer-split-chinese` | 4099 | 41015 | 1584 | 608 | 608 | 613 | 45015 | 5232 | 2089 | 8 split delimiters on Chinese text |
| `tokenizer-split-mixed` | 4099 | 41237 | 1584 | 608 | 608 | 613 | 43919 | 5232 | 2089 | 8 split delimiters on mixed UTF-8 |
| `csv` | 4099 | 41013 | 1061 | 608 | 608 | 613 | 41011 | 3425 | 2086 | comma, CR, LF, quote |
| `json` | 4099 | 67518 | 2238 | 1002 | 1002 | 1016 | 60176 | 11888 | 3647 | structural, whitespace, quote/escape classes |
| `http` | 4099 | 41013 | 1584 | 608 | 608 | 613 | 41011 | 4975 | 2089 | 8 header separators |
| `database-in` | 4099 | 52613 | 4289 | 1578 | 1833 | 1578 | 68738 | 14464 | 5159 | 12-value `IN` list |
| `image-palette` | 4099 | 55352 | 2641 | 610 | 740 | 610 | 41011 | 9621 | 2079 | 16 palette bytes |
| `network-ports` | 4099 | 45003 | 2216 | 1313 | 1313 | 1318 | 48730 | 6754 | 4130 | 4 ports |
| `sonic-whitespace` | 257 | 1044 | 131 | 114 | 114 | 119 | 1042 | 282 | 87 | first non-whitespace byte |
| `sonic-decimal` | 21 | 270 | 186 | 192 | 191 | 192 | 249 | 194 | 140 | leading digit run, up to 19 digits |
| `simdjson-stage1` | 4099 | 70688 | 5439 | 4667 | 4667 | 4672 | 55146 | 10857 | 4979 | operator and whitespace bitmaps |
| `simdjson-kunpeng-classifier` | 4099 | 70688 | 5439 | 4151 | 4151 | 4160 | 55146 | 10857 | 4470 | same bitmaps with two exact lookups |
| `simdjson-kunpeng-strings` | 4099 | 59987 | 4149 | 4149 | 4155 | 4152 | 38976 | 9565 | 4192 | quote and backslash bitmaps |
| `lemire-classifier` | 1048576 | 17893833 | 1441827 | 1048607 | 1048608 | 1048617 | 14592785 | 2818103 | 1114182 | nibble-table classifier over 1 MiB |
| `stl-first-of-4x14` | 14 | 220 | 51 | 82 | 80 | 35 | 220 | 99 | 75 | first of 4 byte keys |
| `stl-first-of-4x204` | 204 | 2690 | 237 | 148 | 146 | 95 | 2690 | 337 | 117 | first of 4 byte keys, 204-byte buffer |
| `stl-first-of-7x6112` | 6112 | 125350 | 8853 | 2184 | 2182 | 1946 | 125349 | 10988 | 1413 | first of 7 byte keys |
| `stl-first-of-11x2022` | 2022 | 61744 | 4244 | 796 | 1015 | 665 | 61744 | 4971 | 516 | first of 11 byte keys |
| `stl-first-of-u16` | 255 | 4748 | 693 | 236 | 305 | 201 | 4620 | 923 | 170 | first of 6 halfword keys |
| `folly-first-of` | 129 | 403 | 75 | 65 | 65 | 70 | 530 | 152 | 60 | first quote or backslash |
| `folly-first-not-of` | 129 | 532 | 79 | 70 | 70 | 75 | 530 | 174 | 59 | first non-whitespace byte |
| `folly-chm-tag-miss` | 16 | 95 | 17 | 17 | 22 | 19 | 112 | 43 | 17 | CHM tag miss |
| `folly-f14-tag-miss` | 14 | 85 | 17 | 17 | 22 | 19 | 100 | 78 | 17 | F14 tag miss |
| `folly-f14-candidate` | 12 | 86 | 38 | 38 | 43 | 40 | 92 | 109 | 48 | F14 collision then full-key check |
| `simsimd-128x128` | 128 | 4344 | 1619 | 1029 | 1735 | 1029 | 4099 | 1363 | 904 | sorted u16 intersection |
| `simsimd-128x1024` | 128 | 19373 | 9937 | 5315 | 10837 | 5315 | 18243 | 8352 | 4757 | sorted u16 intersection |
| `simsimd-1024x1024` | 1024 | 26122 | 9615 | 5008 | 10515 | 5008 | 24595 | 7977 | 4382 | sorted u16 intersection |
| `simsimd-1024x8192` | 1024 | 140040 | 79601 | 42611 | 86773 | 42611 | 131812 | 66704 | 38021 | sorted u16 intersection |
| `simsimd-partial-block` | 129 | 19220 | 9819 | 5268 | 10705 | 5268 | 18099 | 8279 | 4714 | intersection with a partial block |
| `arm-any-miss` | 65536 | 1245208 | 102423 | 41005 | 41005 | 40988 | 1703958 | 127043 | 28703 | 8-key any-of, no hit |
| `arm-any-1pct` | 65536 | 1910 | 194 | 111 | 111 | 94 | 2606 | 279 | 76 | 8-key any-of, about 1% hits |

See [TOKENIZERS.md](TOKENIZERS.md) for the tokenizer analysis.
Each case keeps its fixture and plain C reference under
`src/workloads/*/bench/` alongside the workload's kernel and keys.
`src/bench/` hosts the runner, and `src/common/` holds shared kernel helpers.

## Validation

`bench-* --check` compares each case with its plain C reference at boundary
lengths and at full size. For output buffers it compares digests over the
whole allocation, including the bytes after the active output. The
`microbench` target times each case and checks result digests against scalar.

All 34 cases passed at RISC-V VLEN 128, 256, 512, and 1024 and at all 16 SVE
widths from 128 to 2048 bits. The `check` target uses `VLENS` to select the
widths. It defaults to the four RISC-V widths above or 128, 256, 512, 1024,
and 2048 on AArch64. It also checks that disabling Zvmatch or SVE raises
SIGILL in binaries that require the feature.

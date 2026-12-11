#!/usr/bin/env bash

# Select the QEMU executable and CPU for each binary in the build directory.
set_qemu_variants() {
  local vlen=$1
  local lmul=${LMUL:-8}
  if [[ -x ${BUILD_DIR}/bench-neon || -x ${BUILD_DIR}/bench-sve2 ]]; then
    : "${QEMU_AARCH64:?Set QEMU_AARCH64 to the qemu-aarch64 executable}"
    if [[ ! ${vlen} =~ ^[1-9][0-9]{2,3}$ ]] ||
       ((vlen < 128 || vlen > 2048 || vlen % 128 != 0)); then
      echo "error: SVE VLEN must be a multiple of 128 bits from 128 to 2048" >&2
      return 2
    fi
    qemu_arch=aarch64
    qemu=${QEMU_AARCH64}
    names=(scalar neon sve2)
    cpus=(max,sve=off max,sve=off "max,sve-default-vector-length=$((vlen / 8))")
  else
    : "${QEMU_RISCV64:?Set QEMU_RISCV64 to the qemu-riscv64 executable}"
    if [[ ! ${lmul} =~ ^(1|2|4|8)$ ]]; then
      echo "error: LMUL must be 1, 2, 4, or 8" >&2
      return 2
    fi
    qemu_arch=riscv64
    qemu=${QEMU_RISCV64}
    names=(scalar "rvv-lmul${lmul}" "zvmatch-lmul${lmul}"
           "zvmatch-vx-lmul${lmul}" "zvmatch-vs-lmul${lmul}")
    local rvv_cpu="max,v=true,vlen=${vlen},zvmatch=false"
    local zvmatch_cpu="max,v=true,vlen=${vlen},zvmatch=true"
    cpus=(max,v=false,zvmatch=false "${rvv_cpu}" "${zvmatch_cpu}"
          "${zvmatch_cpu}" "${zvmatch_cpu}")
  fi
  if [[ ! -x ${qemu} ]]; then
    echo "error: QEMU executable is missing or not executable: ${qemu}" >&2
    return 1
  fi
}

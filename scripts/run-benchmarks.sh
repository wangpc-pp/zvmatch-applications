#!/usr/bin/env bash

set -euo pipefail

if [[ $# -gt 3 ]]; then
  echo "usage: $0 [build-directory [--list | workload [iterations]]]" >&2
  exit 2
fi

BUILD_DIR=${1:-${BUILD_DIR:-build}}
if [[ $# -gt 0 ]]; then
  shift
fi
: "${QEMU_RISCV64:?Set QEMU_RISCV64 to the qemu-riscv64 executable}"
VLEN=${VLEN:-128}

scalar_cpu="max,v=false,zvmatch=false"
rvv_cpu="max,v=true,vlen=${VLEN},zvmatch=false"
zvmatch_cpu="max,v=true,vlen=${VLEN},zvmatch=true"

if [[ $# -eq 1 && $1 == --list ]]; then
  exec "${QEMU_RISCV64}" -cpu "${scalar_cpu}" "${BUILD_DIR}/bench-scalar" --list
fi

results=$(mktemp -d)
trap 'rm -r "${results}"' EXIT

run_variant() {
  local variant=$1 cpu=$2
  shift 2
  "${QEMU_RISCV64}" -cpu "${cpu}" "${BUILD_DIR}/bench-${variant}" "$@" |
    tee "${results}/${variant}"
  awk 'NR > 2 {print $1, $2, $3, $5}' "${results}/${variant}" \
    >"${results}/${variant}.results"
}

run_variant scalar "${scalar_cpu}" "$@"
run_variant rvv "${rvv_cpu}" "$@"
run_variant zvmatch "${zvmatch_cpu}" "$@"
run_variant zvmatch-vx "${zvmatch_cpu}" "$@"
run_variant zvmatch-vs "${zvmatch_cpu}" "$@"

for variant in rvv zvmatch zvmatch-vx zvmatch-vs; do
  if ! diff -u "${results}/scalar.results" "${results}/${variant}.results"; then
    echo "error: ${variant} benchmark results differ from scalar" >&2
    exit 1
  fi
done

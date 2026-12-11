#!/usr/bin/env bash

set -euo pipefail
ulimit -c 0

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "${SCRIPT_DIR}/qemu-variants.sh"

if [[ $# -gt 1 ]]; then
  echo "usage: $0 [build-directory]" >&2
  exit 2
fi

BUILD_DIR=${1:-${BUILD_DIR:-build}}
set_qemu_variants 128

run_variant() {
  local index=$1
  echo "=== ${names[index]} ==="
  "${qemu}" -cpu "${cpus[index]}" "${BUILD_DIR}/bench-${names[index]}" --check
}

run_variant 0
if [[ ${qemu_arch} == aarch64 ]]; then
  run_variant 1
  VLENS=${VLENS:-"128 256 512 1024 2048"}
  for vlen in ${VLENS}; do
    set_qemu_variants "${vlen}"
    echo
    echo "=== VLEN=${vlen} ==="
    run_variant 2
  done
else
  VLENS=${VLENS:-"128 256 512 1024"}
  LMULS=${LMULS:-"1 2 4 8"}
  for lmul in ${LMULS}; do
    LMUL=${lmul}
    for vlen in ${VLENS}; do
      set_qemu_variants "${vlen}"
      echo
      echo "=== LMUL=${lmul} VLEN=${vlen} ==="
      for ((index = 1; index < ${#names[@]}; ++index)); do
        run_variant "${index}"
      done
    done
  done
fi

check_feature_gate() {
  local binary=$1
  local cpu=$2
  local negative_status=0
  bash -c '"$1" -cpu "$2" "$3" >/dev/null 2>&1' \
    _ "${qemu}" "${cpu}" "${BUILD_DIR}/${binary}" 2>/dev/null ||
    negative_status=$?
  if [[ ${negative_status} -ne 132 ]]; then
    echo "error: ${binary} returned ${negative_status} instead of SIGILL with CPU ${cpu}" >&2
    exit 1
  fi
}

if [[ ${qemu_arch} == aarch64 ]]; then
  check_feature_gate bench-sve2 max,sve=off
else
  for lmul in ${LMULS}; do
    for binary in zvmatch zvmatch-vx zvmatch-vs; do
      check_feature_gate "bench-${binary}-lmul${lmul}" \
        max,v=true,vlen=128,zvmatch=false
    done
  done
fi
echo "Negative feature-gate check passed (status=132)"

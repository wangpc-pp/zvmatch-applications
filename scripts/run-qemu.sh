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
set_qemu_variants run 128

run_variant() {
  local index=$1
  local executable="${BUILD_DIR}/run-${names[index]}"
  echo "=== ${names[index]} ==="
  "${qemu}" -cpu "${cpus[index]}" "${executable}"
  "${qemu}" -cpu "${cpus[index]}" "${executable}" --short
}

run_variant 0
if [[ ${qemu_arch} == aarch64 ]]; then
  run_variant 1
  first_vector=2
  VLENS=${VLENS:-"128 256 512 1024 2048"}
else
  first_vector=1
  VLENS=${VLENS:-"128 256 512 1024"}
fi

for vlen in ${VLENS}; do
  set_qemu_variants run "${vlen}"
  echo
  echo "=== VLEN=${vlen} ==="
  for ((index = first_vector; index < ${#names[@]}; ++index)); do
    run_variant "${index}"
  done
done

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
  check_feature_gate run-sve2 max,sve=off
else
  for binary in run-zvmatch run-zvmatch-vx run-zvmatch-vs; do
    check_feature_gate "${binary}" max,v=true,vlen=128,zvmatch=false
  done
fi
echo "Negative feature-gate check passed (status=132)"

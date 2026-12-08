#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "${SCRIPT_DIR}/qemu-variants.sh"

if [[ $# -gt 3 ]]; then
  echo "usage: $0 [build-directory [--list | workload [iterations]]]" >&2
  exit 2
fi

BUILD_DIR=${1:-${BUILD_DIR:-build}}
if [[ $# -gt 0 ]]; then
  shift
fi
VLEN=${VLEN:-128}
set_qemu_variants bench "${VLEN}"

if [[ $# -eq 1 && $1 == --list ]]; then
  exec "${qemu}" -cpu "${cpus[0]}" "${BUILD_DIR}/bench-scalar" --list
fi

results=$(mktemp -d)
trap 'rm -r "${results}"' EXIT

run_variant() {
  local variant=$1 cpu=$2
  shift 2
  "${qemu}" -cpu "${cpu}" "${BUILD_DIR}/bench-${variant}" "$@" |
    tee "${results}/${variant}"
  awk 'NR > 2 {print $1, $2, $3, $5}' "${results}/${variant}" \
    >"${results}/${variant}.results"
}

for index in "${!names[@]}"; do
  run_variant "${names[index]}" "${cpus[index]}" "$@"
done

for variant in "${names[@]:1}"; do
  if ! diff -u "${results}/scalar.results" "${results}/${variant}.results"; then
    echo "error: ${variant} benchmark results differ from scalar" >&2
    exit 1
  fi
done

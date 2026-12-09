#!/usr/bin/env bash

set -euo pipefail
ulimit -c 0

SCRIPT_DIR=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
source "${SCRIPT_DIR}/qemu-variants.sh"

if [[ $# -gt 3 ]]; then
  echo "usage: $0 [build-directory [workload [iterations]]]" >&2
  exit 2
fi

BUILD_DIR=${1:-${BUILD_DIR:-build}}
: "${QEMU_INSN_PLUGIN:?Set QEMU_INSN_PLUGIN to the QEMU libinsn.so plugin}"

VLEN=${VLEN:-128}
DEFAULT_MATCHES="vmmatch.vs vmmatch.vx vmseq vmsne vfirst.m vcpop.m vsm.v vrgather.vv"
set_qemu_variants "${VLEN}"
if [[ ${qemu_arch} == aarch64 ]]; then
  DEFAULT_MATCHES=""
fi
MATCHES=${QEMU_INSN_MATCHES:-${DEFAULT_MATCHES}}

if [[ ! -f ${QEMU_INSN_PLUGIN} ]]; then
  echo "error: QEMU_INSN_PLUGIN does not exist: ${QEMU_INSN_PLUGIN}" >&2
  exit 1
fi

match_arguments=""
for match in ${MATCHES}; do
  match_arguments+=",match=${match}"
done

printf "%-10s %15s" "variant" "total-insns"
for match in ${MATCHES}; do
  printf " %12s" "${match}"
done
printf "\n"

log_file=$(mktemp)
trap 'rm -f "${log_file}"' EXIT

for index in "${!names[@]}"; do
  plugin_arguments="inline=true"
  if [[ ${names[index]} != scalar ]]; then
    plugin_arguments+="${match_arguments}"
  fi

  # Keep guest startup independent of the host environment.
  if ! env -i "${qemu}" \
    -cpu "${cpus[index]}" \
    -plugin "${QEMU_INSN_PLUGIN},${plugin_arguments}" \
    -d plugin \
    "${BUILD_DIR}/bench-${names[index]}" "${@:2}" \
    >/dev/null 2>"${log_file}"; then
    echo "error: QEMU instruction profiling failed for ${names[index]}" >&2
    cat "${log_file}" >&2
    exit 1
  fi

  if ! awk -v variant="${names[index]}" -v matches="${MATCHES}" '
    /^total insns:/ { total = $3 }
    $1 == "Match:" {
      name = $2
      sub(/,$/, "", name)
      if (!(name in hits))
        hits[name] = $4
    }
    END {
      if (total == "")
        exit 1
      printf "%-10s %15s", variant, total
      count = split(matches, names)
      for (i = 1; i <= count; ++i)
        printf " %12s", variant != "scalar" && names[i] in hits ? hits[names[i]] : "0"
      printf "\n"
    }
  ' "${log_file}"; then
    echo "error: QEMU instruction plugin did not report a total" >&2
    cat "${log_file}" >&2
    exit 1
  fi
done

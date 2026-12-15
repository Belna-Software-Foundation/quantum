#!/usr/bin/env bash
# Build and run the tests. Exits nonzero if anything fails to build or a test
# fails.
#
#   Scripts/Test.sh [Configuration...] [options] [-- test name filter]
#
#   Configuration  host-64    64-bit host, AddressSanitizer + UBSan
#                  host-32    32-bit host, AddressSanitizer + UBSan
#                  host-tsan  64-bit host, ThreadSanitizer
#                  (default: all of them)
#   -c, --clean    delete each configuration's build first
#   -h, --help     show this help
#
# Builds go to Build/Testing/<Configuration>.

set -euo pipefail

RootDirectory="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
AllConfigurations=(host-64 host-32 host-tsan)

Configurations=()
Clean=false
Filter=()

ShowHelp() {
  sed -n '2,/^$/{s/^# \{0,1\}//;p}' "${BASH_SOURCE[0]}"
}

while (($#)); do
  case "$1" in
    -c|--clean) Clean=true ;;
    -h|--help) ShowHelp; exit 0 ;;
    --) shift; Filter=("$@"); break ;;
    -*) echo "Unknown option: $1 (see --help)" >&2; exit 2 ;;
    *)
      if [[ ! " ${AllConfigurations[*]} " == *" $1 "* ]]; then
        echo "Unknown configuration: $1" \
          "(expected one of: ${AllConfigurations[*]})" >&2
        exit 2
      fi
      Configurations+=("$1")
      ;;
  esac
  shift
done

if ((${#Configurations[@]} == 0)); then
  Configurations=("${AllConfigurations[@]}")
fi

cd "$RootDirectory"

export ASAN_OPTIONS="detect_leaks=1:abort_on_error=1"
export UBSAN_OPTIONS="print_stacktrace=1"
export TSAN_OPTIONS="halt_on_error=1"
# Symbolize sanitizer reports from local debug info only; no debuginfod.
export DEBUGINFOD_URLS=""

Failed=()

for Configuration in "${Configurations[@]}"; do
  echo "==> $Configuration"

  case "$Configuration" in
    host-64) Bits=64; Sanitizers="address,undefined" ;;
    host-32) Bits=32; Sanitizers="address,undefined" ;;
    host-tsan) Bits=64; Sanitizers="thread" ;;
  esac

  BuildDirectory="Build/Testing/$Configuration"

  if $Clean; then
    rm -rf "$BuildDirectory"
  fi

  if [[ ! -f "$BuildDirectory/CMakeCache.txt" ]]; then
    cmake -S Source/System/Kernel/Testing -B "$BuildDirectory" -G Ninja \
      -D CMAKE_CXX_COMPILER=clang++ \
      -D HostBits="$Bits" \
      -D Sanitizers="$Sanitizers" \
      > /dev/null
  fi

  if cmake --build "$BuildDirectory" \
    && "$BuildDirectory/HostTests" "${Filter[@]}"; then
    :
  else
    Failed+=("$Configuration")
  fi
done

if ((${#Failed[@]} != 0)); then
  echo "FAILED: ${Failed[*]}" >&2
  exit 1
fi

echo "All configurations passed."

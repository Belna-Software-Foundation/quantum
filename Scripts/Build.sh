#!/usr/bin/env bash
# Configure and build one or more presets, optionally booting the result.
#
#   Scripts/Build.sh [Preset...] [options] [-- extra QEMU arguments]
#
#   Preset         i586-Debug, i586-Release, x86_64-Debug (default),
#                  x86_64-Release
#   -a, --all      build all four presets
#   -c, --clean    delete Build/<Preset> first and configure from scratch
#   -r, --run      boot the build in QEMU afterwards (one preset only)
#   -d, --debug    like --run, but start halted with a GDB server on :1234
#   -v, --verbose  show full compiler command lines
#   -h, --help     show this help
#
# Examples:
#   Scripts/Build.sh                      # build x86_64-Debug
#   Scripts/Build.sh i586-Debug --run     # build and boot i586
#   Scripts/Build.sh --all --clean        # fresh build of everything

set -euo pipefail

RootDirectory="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
AllPresets=(i586-Debug i586-Release x86_64-Debug x86_64-Release)

Presets=()
Clean=false
Run=false
Debug=false
Verbose=false
ExtraArguments=()

ShowHelp() {
  sed -n '2,/^$/{s/^# \{0,1\}//;p}' "${BASH_SOURCE[0]}"
}

while (($#)); do
  case "$1" in
    -a|--all) Presets=("${AllPresets[@]}") ;;
    -c|--clean) Clean=true ;;
    -r|--run|-run) Run=true ;;
    -d|--debug) Run=true; Debug=true ;;
    -v|--verbose) Verbose=true ;;
    -h|--help) ShowHelp; exit 0 ;;
    --) shift; ExtraArguments=("$@"); break ;;
    -*) echo "Unknown option: $1 (see --help)" >&2; exit 2 ;;
    *)
      if [[ ! " ${AllPresets[*]} " == *" $1 "* ]]; then
        echo "Unknown preset: $1" \
          "(expected one of: ${AllPresets[*]})" >&2
        exit 2
      fi
      Presets+=("$1")
      ;;
  esac
  shift
done

if ((${#Presets[@]} == 0)); then
  Presets=(x86_64-Debug)
fi

if $Run && ((${#Presets[@]} != 1)); then
  echo "--run needs exactly one preset (got: ${Presets[*]})" >&2
  exit 2
fi

cd "$RootDirectory"

for Preset in "${Presets[@]}"; do
  echo "==> $Preset"

  if $Clean; then
    rm -rf "Build/$Preset"
  fi

  if [[ ! -f "Build/$Preset/CMakeCache.txt" ]]; then
    cmake --preset "$Preset"
  fi

  BuildArguments=()

  if $Verbose; then
    BuildArguments+=(--verbose)
  fi

  cmake --build --preset "$Preset" "${BuildArguments[@]}"
done

if $Run; then
  RunArguments=("${Presets[0]}" --no-build)

  if $Debug; then
    RunArguments+=(--debug)
  fi

  exec Scripts/Run.sh "${RunArguments[@]}" -- "${ExtraArguments[@]}"
fi

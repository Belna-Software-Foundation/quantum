#!/usr/bin/env bash
# Build a preset and boot it in a QEMU window, with COM1 on this terminal.
#
#   Scripts/Run.sh [Preset] [options] [-- extra QEMU arguments]
#
#   Preset      i586-Debug (default), i586-Release
#   --debug     start halted with a GDB server on localhost:1234
#               (gdb Build/<Preset>/Source/System/Kernel/Kernel.elf
#                  -ex 'target remote :1234')
#   --headless  no QEMU window; serial output only (for SSH sessions)
#   --no-build  boot the existing image without building first
#               (Scripts/Build.sh --run uses this)
#
# Stop QEMU by closing its window or with Ctrl-C here.

set -euo pipefail

RootDirectory="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
Preset="i586-Debug"
DebugArguments=()
DisplayArguments=()
ExtraArguments=()
Build=true

while (($#)); do
  case "$1" in
    --debug) DebugArguments=(-s -S); shift ;;
    --headless) DisplayArguments=(-display none); shift ;;
    --no-build) Build=false; shift ;;
    --) shift; ExtraArguments=("$@"); break ;;
    -*) echo "Unknown option: $1" >&2; exit 2 ;;
    *) Preset="$1"; shift ;;
  esac
done

case "$Preset" in
  i586-*) Emulator=(qemu-system-i386 -cpu pentium) ;;
  *) echo "Unknown preset: $Preset" >&2; exit 2 ;;
esac

cd "$RootDirectory"

if $Build; then
  Scripts/Build.sh "$Preset"
elif [[ ! -f "Build/$Preset/Quantum.iso" ]]; then
  echo "Build/$Preset/Quantum.iso does not exist;" \
    "build it first (Scripts/Build.sh $Preset)." >&2
  exit 1
fi

exec "${Emulator[@]}" \
  -m 128M \
  -cdrom "Build/$Preset/Quantum.iso" \
  -serial stdio \
  "${DisplayArguments[@]}" \
  -no-reboot \
  -no-shutdown \
  "${DebugArguments[@]}" \
  "${ExtraArguments[@]}"

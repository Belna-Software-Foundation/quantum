# Quantum

Quantum is a BeOS-inspired operating system written in C++.
Media-first, capability-based, and built clean-slate with no Linux or BSD
baggage.

It is at an early stage. Today it is a kernel for 32-bit x86 (Pentium and
later) that boots through GRUB, sets up its devices, memory management,
interrupts, a clock and threads, reports what it found, loads and runs a first
program in user mode, and shows what you type on the keyboard.

## Requirements

Quantum is built on Linux with Clang; no separate cross compiler is needed. On
Ubuntu or Debian, install everything with:

```sh
sudo apt install clang lld llvm cmake ninja-build \
  grub-pc-bin grub2-common xorriso mtools \
  qemu-system-x86 \
  g++-multilib libclang-rt-dev
```

| Packages | Needed for |
|---|---|
| `clang`, `lld`, `llvm`, `cmake`, `ninja-build` | Building the kernel |
| `grub-pc-bin`, `grub2-common`, `xorriso`, `mtools` | Making the bootable ISO |
| `qemu-system-x86` | Running it |
| `g++-multilib`, `libclang-rt-dev` | Building the tests, including for 32-bit |

CMake must be 3.28 or newer. Quantum is developed with Clang 21 on Ubuntu
26.04; older versions of Clang are untested.

## Building

```sh
Scripts/Build.sh
```

This builds the `i586-Debug` preset and writes a bootable image to
`Build/i586-Debug/Quantum.iso`. Other common uses:

```sh
Scripts/Build.sh i586-Release    # the optimized build
Scripts/Build.sh --all           # both presets
Scripts/Build.sh --clean         # delete the preset's build and start over
```

The image also holds the files in `Source/System/Boot/Files/`, which GRUB loads
together with the kernel. Programs can read them. Add your own, but keep
`Welcome.txt`, which the first program shows. How the image is put together is
explained in [Docs/BootImage.md](Docs/BootImage.md).

Debug builds include extra checks, such as detecting memory that is freed
twice, and test parts of the kernel during boot.

The script is a thin wrapper around CMake presets, so this works too:

```sh
cmake --preset i586-Debug
cmake --build --preset i586-Debug
```

## Writing a program

A program is a folder in `Source/System/Programs/`, listed in the
`CMakeLists.txt` there. `Hello` is an example. It needs a `CMakeLists.txt` with
one line:

```cmake
AddProgram(NAME Greeter SOURCES Main.cpp)
```

and a `Main` function, which gets a console to write to and a folder with files
to read:

```cpp
#include <Program.hpp>

UInt32 Main(Runtime::StartingObjects& objects) {
  return objects.Console.Write("Good morning!\n") ? 0 : 1;
}
```

The build puts it in the image as `/Programs/Greeter`. Programs can't start
other programs yet: the kernel runs only the one that `FIRST_PROGRAM` names in
`Source/System/Boot/CMakeLists.txt`. There is no C or C++ standard library.
Programs use the Runtime kit in `Source/Libraries/Runtime/` and the Core library
in `Source/Libraries/Core/`.

## Running

```sh
Scripts/Run.sh
```

This builds `i586-Debug` and boots it in QEMU. The kernel writes to the screen
in the QEMU window, and to the serial port, which is connected to your terminal.
A successful boot looks like this, with slightly different numbers:

```text
Memory: DMA 15252 KiB free of 15252 KiB
Memory: Normal 113508 KiB free of 113792 KiB
Memory: HighMem 0 KiB free of 0 KiB
Memory: mapping area 258048 KiB free
Clock: 1000 Hz, 77 ms since the timer started
Interrupts: 77 handled, 0 unhandled, 0 spurious
Device: COM1 serial port, running
Device: VGA display, running
Device: 8259 interrupt controller, running
Device: 8254 timer, running
Device: PS/2 keyboard controller, running
Files: 2 from the bootloader, 20 KiB
Hello from user mode!
Welcome to Quantum!
This text is from a file in the boot archive.
Program "/Programs/Hello" exited with code 0
Keyboard: ready, type something
```

Click into the QEMU window and type: the text appears there and in the terminal.
Keys that type nothing appear by name, such as `[Page Up]`. If QEMU has captured
the mouse, Ctrl-Alt-G releases it. What you type in the terminal does not reach
the kernel.

Close the window or press Ctrl-C in the terminal to stop QEMU.

```sh
Scripts/Run.sh i586-Release      # boot the optimized build
Scripts/Run.sh --headless        # no window, for example over SSH
Scripts/Run.sh -- -m 1G          # pass options after -- to QEMU
```

### Debugging

Start QEMU halted, waiting for a debugger:

```sh
Scripts/Run.sh --debug
```

Then connect GDB (the `gdb` package) from another terminal:

```sh
gdb Build/i586-Debug/Source/System/Kernel/Kernel.elf \
  -ex 'target remote :1234' \
  -ex 'hbreak Main' \
  -ex 'continue'
```

The first breakpoint has to be a hardware one (`hbreak`), because the kernel is
not in memory yet when GDB connects.

## Testing

```sh
Scripts/Test.sh
```

The tests build the kernel's portable code, such as the memory allocators, as a
normal Linux program and run it without an emulator. They run in three
configurations:

| Configuration | Build | Looks for |
|---|---|---|
| `host-64` | 64-bit | Memory errors and undefined behavior |
| `host-32` | 32-bit, like the kernel | Memory errors and undefined behavior |
| `host-tsan` | 64-bit | Data races between threads |

To run less than everything, name a configuration, a part of the test names, or
both:

```sh
Scripts/Test.sh host-64            # one configuration
Scripts/Test.sh -- Heap            # only tests with "Heap" in their name
Scripts/Test.sh host-64 -- Heap
```

The script exits with an error if anything fails to build or any test fails.

Every script explains its options at the top of its file; `Scripts/Build.sh` and
`Scripts/Test.sh` also print them with `--help`.

## Finding your way around

| Path | Contents |
|---|---|
| `Source/Libraries/Core/` | The library that the kernel and all programs build on |
| `Source/Libraries/KernelInterface/` | What the kernel and the programs have to agree on |
| `Source/Libraries/Runtime/` | The library that every program uses |
| `Source/System/Kernel/` | The kernel |
| `Source/System/Kernel/Arch/` | Code for a specific processor architecture |
| `Source/System/Kernel/Testing/` | The tests and their framework |
| `Source/System/Programs/` | The programs |
| `Source/System/Boot/` | GRUB configuration, the bootable ISO and the files in it |
| `Scripts/` | Build, run and test scripts |
| `Docs/BootImage.md` | What the boot image consists of, and how it is built |
| `Docs/CodingStyle.md` | The coding style; read it before changing code |

Before submitting a change, build both presets with `Scripts/Build.sh --all` and
run `Scripts/Test.sh`.

---

Copyright 2026 Belna Software Foundation.
Licensed under GPL v2.0. See LICENSE.md for details.

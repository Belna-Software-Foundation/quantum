# Quantum

Quantum is a hobby operating system: a freestanding C++20 kernel for 32-bit x86
(i586), booted by GRUB through Multiboot2. It is mid-rewrite; most of the
existing code is the memory subsystem (buddy page allocator, per-CPU page
cache, slab caches, heap).

**Read `Docs/CodingStyle.md` before writing or changing code.** It is the style
guide, and every rule in it applies. The rules people miss most often:

- A blank line between kinds of statement (declarations, a run of checks, an
  update, a control statement, a `return`).
- An exiting guard (`Panic`, `return`, `continue`, `break`) puts the rest of the
  block in an `else`. Guards in a row become one `if` / `else if` / `else` chain.
- Multi-line conditions open with `if (`, take one operand per line with the
  operator at the end, and close with `) {` on its own line.
- Designated initializers (`{.Name = ..., .ObjectSize = ...}`) put one member
  per line, with the braces on their own lines, even when they would fit on
  one line.
- Namespace-scope variables are PascalCase with no prefix letter
  (`KernelPageAllocator`, `MaskedLines`).
- File `@brief`s start with `Declares` (`.hpp`), `Implements` (`.cpp`, or a
  `.hpp` that holds the code) or `Defines` (only types, constants or macros).
- Global objects are used directly (`KernelHeap.Allocate()`), with no getter or
  forwarding function around them.
- Doc comments name our own code with `@ref`, explain things without assuming
  knowledge of other systems, and put text longer than three lines on the line
  after its tag.
- PascalCase data members, `Get` getters, a space before brace initializers
  (`Foo {1}`), Doxygen file headers.

## Build and test

```sh
Scripts/Build.sh                 # configure + build i586-Debug
Scripts/Build.sh --all           # i586-Debug and i586-Release
Scripts/Build.sh --run           # build and boot in a QEMU window (serial on terminal)
Scripts/Run.sh --headless        # boot without a window, serial only
Scripts/Test.sh                  # host tests: host-64, host-32, host-tsan
Scripts/Test.sh host-64 -- Slab  # one configuration, tests whose names match
```

Kernel builds go to `Build/<Preset>`, and host tests to
`Build/Testing/<Configuration>`. Before calling a change done, build both i586
presets and run `Scripts/Test.sh`, which covers all three configurations. A
class template that nothing instantiates is not fully checked by the compiler,
so give new templates a host test.

## Layout

- `Source/System/Kernel/`: the kernel. Includes are rooted here
  (`<Memory/PageAllocator.hpp>`).
  - `Arch/x86/`: code valid on every x86 subarch. `Arch/x86/i586/`: i586-only
    code, the entry point (`Entry.asm`) and the linker script (`Kernel.ld`).
  - `Memory/`, `Sync/`, `Interrupts/`, `Time/`: portable subsystems, all in
    namespace `Kernel`.
    `Memory/Memory` brings up the page allocator, page cache, heap and
    `VirtualMemory` (`InitializeMemory()`). The global instances are
    `KernelPageAllocator`, `KernelPageCache` and `KernelVirtualMemory`, and
    `KernelHeap` in `Memory/Heap`.
  - `Console`: `Print()`, `PrintLine()` and `Put()`, which write to every
    `IOutputSink` added with `AddOutputSink()`. `Arch::KernelSerial` (COM1) is
    the only sink so far.
  - `Boot/`: readers for what the bootloader passes (`Multiboot2Information`).
  - `Testing/`: a separate CMake project of host tests. `Framework/` is the test
    framework, `Host/` holds the tests, and `Host/Fakes/` has host
    implementations of the `Arch` functions. Shared test code is in
    namespace `Kernel::Testing`.
  - `CMake/`: the kernel's own CMake helpers. The memory source list shared with
    the tests is `CMake/KernelMemorySources.cmake`.
- `Source/System/Boot/`: builds the GRUB ISO. `Source/Tools/`: host tools.
- `Toolchains/i586.cmake`: the clang cross toolchain (`i586-unknown-none-elf`,
  linked with `ld.lld`, LTO with `llvm-ar`).

## Architecture rules

- Portable code calls architecture code only as `Arch::...`. `Kernel/Arch.hpp`
  is the only place that picks the architecture (`QUANTUM_ARCH_X86` →
  `namespace Kernel::Arch { using namespace x86; }`). Its umbrella header
  exposes only `CPU`, `CurrentCPU`, `Interrupts`, `MappingArea`,
  `PhysicalMemory`, `Serial` and `Timer`. Port I/O, paging control
  (`Paging.hpp`), `Layout`, the i586 page table entries, the descriptor
  tables, the interrupt entry code and `HardwareInterrupts.hpp` stay
  x86-internal.
- There is no x86_64 port; it will come back later as amd64.
- The kernel builds everything except `Main.cpp` and `Entry.asm` into static
  libraries, so code that nothing references stays out of the image.
- Physical memory zones are `Dma`, `Normal` and `HighMem`.
- i586 kernel address space (top 1 GiB): the direct map of physical memory
  below 768 MiB at `0xC000_0000`, mapped with 4 MiB pages by
  `PhysicalMemory::InitializeDirectMap()`, then the `MappingArea`
  (`0xF000_0000`–`0xFFC0_0000`) for single 4 KiB pages. Its page tables are
  allocated once at boot, so the kernel's page directory entries never change
  after boot. The top 4 MiB is unused.
- `VirtualMemory` owns the mapping area: it hands out ranges (each with
  an unmapped guard page after it) for `Allocate()` (virtually contiguous,
  backed page by page, HighMem first), `MapDevice()` (uncached) and
  `MapPage()` (HighMem pages; direct-mapped pages need no mapping). Code
  should go through it rather than call `Arch::MappingArea` directly.
- CPU exceptions: `Arch::InitializeCPU()` loads the kernel's own GDT, a task
  state and an IDT for vectors 0–31 (`Arch/x86/i586/DescriptorTables`,
  `Exceptions`). A double fault switches to a separate task with its own
  stack, so a broken kernel stack is still reported. Page faults go to the
  portable `HandlePageFault()` (`Memory/PageFault`), which nothing can
  resolve yet; it explains the address (null page, guard page, unused area)
  using `VirtualMemory::DescribeAddress()`, which takes no lock. Every
  other exception except `INT3` reports the registers and panics.
- Hardware interrupts: the 8259 PICs are remapped to vectors 32–47 with every
  line masked (`Arch/x86/Interrupts`); `i586/Interrupts.asm` has entries
  for all 48 vectors and `HandleInterrupt` routes them. A line's interrupt
  goes to the portable `HandleInterruptLine()` and the `InterruptDispatcher`
  table (`Interrupts/`); `SetInterruptHandler()` sets a handler and unmasks
  the line. Handlers run with interrupts disabled; spurious IRQ 7/15 are
  dropped in the arch code. The PIT (`Arch/x86/Timer`) ticks line 0 at
  `Clock::TickFrequency` (1000 Hz) into the system clock (`Time/`), which
  backs `Sleep()`. Only the timer line is unmasked.
- Host tests run the memory code over fakes: fake physical memory is a
  `memfd` mapped as the arena, and the fake `MappingArea` maps its pages
  into a reserved area, so writes through a mapping really reach the frame.
- Kernel output goes through the console, never straight to
  `Arch::KernelSerial`. `Print()` stores its text in an `OutputBuffer` under a
  spinlock, then one caller at a time sends what is stored to the sinks with
  interrupts as they were. Each call's text stays together, so write a whole
  line with one call. Interrupt handlers can print. Code that stops the kernel
  calls `BeginEmergencyOutput()` first (`Panic()` does), which skips the lock
  and writes directly. `\n` becomes `\r\n` in the serial sink. The compiler
  checks formats: `%zu` for `Size`, `%ju` for `UInt64`, `%p` for addresses
  (`address.ToPointer<void>()`).
- Boot order in `Main`: console, direct map, `InitializeCPU` (debug builds
  check that `INT3` comes back through its handler), `InitializeInterrupts`
  (PICs, all masked), Multiboot2 memory map (with the kernel image and boot
  information reserved), `InitializeMemory` (page allocator, page
  cache, heap, `MappingArea`, `VirtualMemory`), then debug-only
  self-checks of `MappingArea` and `VirtualMemory`, then the system
  clock and `Arch::EnableInterrupts()` (debug builds check that ticks arrive
  and `Sleep()` waits long enough), then the memory and clock report.
- No global constructors run; global kernel objects must be
  constant-initialized.

## Working in this repo

- Don't run clang-format over whole files. `.clang-format` doesn't describe
  the multi-line condition layout, and it reflows hand-formatted code. Format
  only the lines you change, or format by hand.
- Keep refactors behavior-neutral. If you find a bug while refactoring, report
  it rather than fixing it inside the refactor.
- The editor uses clangd (see `.clangd`). Kernel sources use
  `Build/i586-Debug`, and `Testing/` uses `Build/Testing/host-64`. That database
  exists only after `Scripts/Test.sh` has run once.

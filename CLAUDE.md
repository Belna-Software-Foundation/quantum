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
- Global objects are used directly (`KernelHeap.Allocate()`,
  `KernelClock.Sleep()`), with no getter or forwarding function around them.
- State with functions around it is a class with an instance. Interfaces are
  for implementations chosen at run time (`IOutputSink`, `IInterruptHandler`);
  architecture classes are plain classes.
- Lists, per-CPU arrays and bit arrays use `LinkedList`, `LinkedStack`,
  `CPULocal` and `Bitmap`; a scope with interrupts off uses `InterruptGuard`.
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
    Both are laid out like the kernel itself: code that belongs to a subsystem
    goes in `Interrupts/`, `Memory/` or `Time/`. The processor (`CPU`,
    `CurrentCPU`, `DescriptorTables`), `Serial` and `PortIO` are at the top.
  - `Memory/`, `Sync/`, `Interrupts/`, `Time/`: portable subsystems, all in
    namespace `Kernel`.
    `Memory/Memory` brings up the page allocator, page cache, heap and kernel
    address space (`InitializeMemory()`). The global instances are
    `KernelPageAllocator`, `KernelPageCache` and `KernelSpace` (a
    `KernelAddressSpace`), and `KernelHeap` in `Memory/Heap`. The others are
    `KernelInterrupts` (`Interrupts/InterruptDispatcher`) and `KernelClock`
    (`Time/Clock`).
  - `Console/`: `Print()`, `PrintLine()` and `Put()` (`Console/Console`), which
    write to every `IOutputSink` added with `AddOutputSink()`.
    `Arch::SerialCOM1` is the only sink so far. `Formatter` does the
    `printf`-style formatting into any `IOutputSink`, and `OutputBuffer` holds
    the console's text until it is sent.
  - `Structures/`: the shared data structures, header-only. `LinkedList` and
    `LinkedStack` (intrusive, for nodes with `Next` and `Previous`) and
    `Bitmap` (a view over `UInt32` words).
  - `CPU/`: portable per-processor code. `PerCPU` (one processor's data) and
    `CPULocal` (one value for each CPU).
  - `Base/`: what every other folder builds on and no subsystem owns. The
    kernel's vocabulary: `Types` (`UInt32`, `Size`), `Macros`, `Debug`
    (`IsDebugBuild`), `Error` and `Result`. And what the compiler and the
    standard library would otherwise provide: `TypeTraits`, `Utility`,
    `VariableArguments`, `New` and `CompilerSupport` (`memcpy` and friends).
  - At the top: only `Main.cpp`, `Arch.hpp` and `Panic`. New code goes in a
    folder.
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
  exposes only `CPU`, `CurrentCPU`, `InterruptController`, `PageTable`,
  `PhysicalMemory`, `Serial` and `Timer`. Port I/O, paging control
  (`Paging.hpp`), `Layout`, the i586 page table entries, the descriptor
  tables and the interrupt entry code stay x86-internal.
- The arch devices are classes with one global each:
  `Arch::KernelInterruptController`, `Arch::KernelTimer`, `Arch::SerialCOM1`
  and `Arch::KernelPageTable`. The host tests link fakes of the same classes.
- There is no x86_64 port; it will come back later as amd64.
- The kernel builds everything except `Main.cpp` and `Entry.asm` into static
  libraries, so code that nothing references stays out of the image.
- Physical memory zones are `DMA`, `Normal` and `HighMem`.
- i586 kernel address space (top 1 GiB): the direct map of physical memory
  below 768 MiB at `0xC000_0000`, mapped with 4 MiB pages by
  `PhysicalMemory::InitializeDirectMap()`, then the mapping area
  (`0xF000_0000`–`0xFFC0_0000`) for single 4 KiB pages, which is the range of
  `Arch::KernelPageTable`. Its page tables are allocated once at boot
  (`PageTable::Initialize()`), so the kernel's page directory entries never
  change after boot. The top 4 MiB is unused.
- `Arch::PageTable` is the arch half of an address space: it maps, unmaps and
  translates single pages within the range it was created with. `AddressSpace`
  (`Memory/AddressSpace`) is the portable half and the base class: it owns the
  ranges of one `PageTable` (each with an unmapped guard page after it), and
  gives derived classes `Reserve()`, `Release()`, `MapFrame()` and
  `UnmapFrame()`. `KernelAddressSpace` extends it with `Allocate()` (virtually
  contiguous, backed page by page, HighMem first), `MapDevice()` (uncached)
  and `MapPage()` (HighMem pages; direct-mapped pages need no mapping). Code
  should go through `KernelSpace` rather than call `Arch::KernelPageTable`
  directly.
- CPU exceptions: `Arch::InitializeCPU()` loads the kernel's own GDT, a task
  state and an IDT for vectors 0–31 (`Arch/x86/i586/DescriptorTables`,
  `Interrupts/Exceptions`). A double fault switches to a separate task with its
  own stack, so a broken kernel stack is still reported. Page faults go to the
  portable `HandlePageFault()` (`Memory/PageFault`), which nothing can resolve
  yet; it explains the address (null page, guard page, unused area) using
  `AddressSpace::DescribeAddress()`, which takes no lock. Every other exception
  except `INT3` reports the registers and panics.
- Hardware interrupts: `Arch::InterruptController`
  (`Arch/x86/Interrupts/InterruptController`) remaps the 8259 PICs to vectors
  32–47 with every line masked; `i586/Interrupts/Interrupts.asm` has entries
  for all 48 vectors and `HandleInterrupt` routes them. A line's interrupt goes
  through `InterruptController::HandleInterrupt()` to
  `KernelInterrupts.Dispatch()`, the portable `InterruptDispatcher` table
  (`Interrupts/`). A handler is an object that implements `IInterruptHandler`;
  `KernelInterrupts.SetHandler()` sets it and unmasks the line. Handlers run
  with interrupts disabled; spurious IRQ 7/15 are dropped in the arch code. The
  PIT (`Arch::Timer`, `Arch/x86/Time/Timer`) ticks line 0 at
  `Clock::TickFrequency` (1000 Hz) into `KernelClock` (`Time/Clock`), which is
  the timer line's handler and has `Sleep()`. Only the timer line is unmasked.
- Host tests run the memory code over fakes: fake physical memory is a
  `memfd` mapped as the arena, and the fake `PageTable` maps its pages
  into a reserved area, so writes through a mapping really reach the frame.
  The fake has one page table, the kernel's.
- Kernel output goes through the console, never straight to
  `Arch::SerialCOM1`. `Print()` stores its text in an `OutputBuffer` under a
  spinlock, then one caller at a time sends what is stored to the sinks with
  interrupts as they were. Each call's text stays together, so write a whole
  line with one call. Interrupt handlers can print. Code that stops the kernel
  calls `BeginEmergencyOutput()` first (`Panic()` does), which skips the lock
  and writes directly. `\n` becomes `\r\n` in the serial sink. The compiler
  checks formats: `%zu` for `Size`, `%ju` for `UInt64`, `%p` for addresses
  (`address.ToPointer<void>()`).
- Boot order in `Main`: console, direct map, `InitializeCPU` (debug builds
  check that `INT3` comes back through its handler),
  `Arch::KernelInterruptController.Initialize()` (PICs, all masked), Multiboot2
  memory map (with the kernel image and boot information reserved),
  `InitializeMemory` (page allocator, page cache, heap, `KernelPageTable`,
  `KernelSpace`), then debug-only self-checks of `KernelPageTable` and
  `KernelSpace`, then `KernelClock.Start()` and `Arch::EnableInterrupts()`
  (debug builds check that ticks arrive and `KernelClock.Sleep()` waits long
  enough), then the memory and clock report.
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

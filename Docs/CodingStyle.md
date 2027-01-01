# Quantum Coding Style

The goal is code that is clean and easy to read. When a rule here and
readability disagree, readability wins, and the rule should be fixed.

`.clang-format` handles the basics (indentation, braces, column limit, include
order) but does not produce the whole layout described here, in particular the
multi-line conditions. Format by hand, or let clang-format touch only the lines
you changed. Running it over a whole file reflows code that is already right.

## Files

- C++ is plain `.hpp` / `.cpp`; no C++20 modules. Headers use `#pragma once`.
- One public type per header, and the header is named after it, in PascalCase
  (`PageAllocator.hpp`).
- Each project folder (`Source/System/Kernel`, `Source/Libraries/Runtime`, ...)
  is its own codebase. Includes are rooted at that folder:
  `<Memory/PageAllocator.hpp>`.
- `Source/Libraries/` has the code that others are linked with or built on, and
  `Source/System/` what is built from it: the kernel, the programs and the boot
  image. A library never uses anything in `Source/System/`.
  - `Core` is the base of everything, the kernel included. It may use nothing
    but itself and the compiler.
  - `KernelInterface` is what the kernel and the programs have to agree on, such
    as the numbers of system calls. It may use only `Core`. Programs can include
    nothing else of the kernel, so what both sides need goes here.
  - `Runtime` is for programs only.
- The headers of a library are included by name alone, `<Result.hpp>`, so none
  can share its name with one at the top of another project or a standard
  header.
- A subsystem with several implementations of one thing has a folder for each:
  `FileSystems/Tar/TarFileSystem.hpp`.
- Every `.hpp`, `.cpp`, `.asm` and `.ld` file starts with a header block:

  ```cpp
  /**
   * @file System/Kernel/Memory/PageCache.hpp
   * @brief Declares the per-CPU caches of free single pages in front of the
   *        @ref Kernel::PageAllocator.
   * @author Brandon Belna (bbelna@aol.com)
   * @copyright Copyright 2026 Belna Software Foundation.
   *            Licensed under GNU GPL v2. See LICENSE.md for details.
   */
  ```

  The `@file` path is relative to `Source/`. The `@brief` of a `.hpp` or `.cpp`
  starts with what the file does:
  - `Declares ...`: a header whose code is in a `.cpp`.
  - `Implements ...`: a `.cpp`, or a header that holds the code itself.
  - `Defines ...`: a header of only types, constants, aliases or macros.

## Includes

One block, sorted alphabetically ignoring case, with no blank lines inside it.
A file that also uses standard headers lists those first, then a blank line,
then Quantum headers. clang-format enforces this.

```cpp
#include <cstring>
#include <vector>

#include <Memory/SlabCache.hpp>
#include <Testing/Framework/Test.hpp>
```

## Namespaces

- Namespaces do not mirror folders. All portable kernel code is directly in
  `Kernel`, with no subsystem namespaces. Put the context in the type name
  instead: `InterruptDispatcher`, not `Interrupts::Dispatcher`.
- The one exception is `Kernel::Testing`, which holds the test framework, the
  controls of the fakes, and helpers shared between test files.
- Avoid bare generic type names such as `Object`, `Lock`, `Entry`, `Table` or
  `Handle`.
- There are no `Detail` namespaces. A helper that one `.cpp` needs goes in an
  anonymous namespace, and one that a class needs is a private member. A helper
  that several files need is ordinary code: it goes next to what uses it, with a
  name that is clear by itself and a comment that says who it is for.
- Architecture code lives in `Kernel::Arch::<arch>` (today `Kernel::Arch::x86`)
  and is always called as `Arch::...` from portable code. Only `Kernel/Arch.hpp`
  chooses the architecture.
- `Core` is in no namespace, since all code builds on it: write `Result`, not
  `Core::Result`. That makes its names taken everywhere, so give nothing else
  the name of something in it, and add to it only what is useful to any code.
- `KernelInterface` is in `Kernel`, since it names things of the kernel:
  `Kernel::SystemCall`.
- Userland libraries each get one top-level namespace, named for the kit, with
  no prefix: `Runtime`, `Interface`, `Storage`, `App`.
- Namespace bodies are indented, with no blank line after the opening brace or
  before the closing one, and no `// namespace` comment on the closing brace.

## Naming

| Thing | Style | Example |
|---|---|---|
| Types, enums, enum values | PascalCase | `PageAllocator`, `MemoryZone::HighMem` |
| Interfaces (only pure virtual functions) | `I` + PascalCase | `IOutputSink` |
| Functions and methods | PascalCase | `AllocatePages()` |
| Data members, public or private | PascalCase | `page->Next`, `cpu.Lock` |
| Constants (`constexpr`) | PascalCase | `MaximumOrder`, `DMAZoneEnd` |
| Locals and parameters | camelCase | `frameEnd`, `highestZone` |
| Mutable namespace-scope variables | PascalCase | `KernelPageAllocator`, `MaskedLines` |
| Template type parameters | PascalCase ending in `Type` | `ValueType`, `ErrorType` |
| Macros | `Q_` + SCREAMING_CASE | `Q_ALWAYS_INLINE` |
| Build defines | `QUANTUM_` + SCREAMING_CASE | `QUANTUM_ARCH_X86`, `QUANTUM_DEBUG` |

- Spell words out (`InterruptDispatcher`, `ControlRegister0Paging`).
  Established short forms such as `Arch`, `CPU`, `DMA` and `IO` are fine.
- Two groups of macros leave out the `Q_`: `VA_START`, `VA_ARG` and
  `VA_END` from `VariableArguments.hpp`, and those of the test framework, where
  checks are named like functions (`TEST`, `Expect`).
- Getters start with `Get` (`GetFreePageCount()`, `GetValue()`). Predicates use
  `Is` or `Has` (`IsFree()`, `HasValue()`); conversions use `To` or `From`
  (`ToAddress()`, `FromPointer()`).
- Variables at namespace scope, in an anonymous namespace or not and
  `thread_local` included, are PascalCase with no prefix letter
  (`Size SpuriousInterrupts;`). Where that would clash with the type's name,
  say which one it is: `PageAllocator KernelPageAllocator;`. `static` variables
  inside a function are locals and stay camelCase.
- A data member may not share its name with a type or method in scope. C++
  forbids `PageCache PageCache;`, though clang accepts it without a word. Rename
  one of them: `BlockState State`, `ConstructorFunction Constructor`.

## Formatting

- 2-space indent, no tabs, 80 columns.
- Attached braces everywhere: `if (...) {`, `class Foo {`, `void F() {`.
- Access modifiers are indented inside the class, and members one level further.
- `public` before `private`.
- `Type* name` and `Type& name`: the `*` and `&` belong to the type.
- Always use braces, even for a one-statement body. Only empty functions and
  blocks may sit on one line.
- Every `case` and `default` has its body in braces too, with a blank line
  between one and the next. Labels that share a body are stacked, and the last
  one opens the brace:

  ```cpp
  switch (specifier.Conversion) {
    case 'd':
    case 'i': {
      PutSigned(specifier, arguments);

      return true;
    }

    default: {
      return false;
    }
  }
  ```

- Brace initializers have a space before the brace:

  ```cpp
  constexpr PageFrameNumber LowMemoryEnd {(1024 * 1024) >> PageShift};
  live.push_back(Allocation {page, order});
  return BootMemoryMap {};
  ```

- Designated initializers always put one member per line, with the braces on
  lines of their own and no comma after the last member, even when everything
  would fit on one line:

  ```cpp
  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );
  ```

  not

  ```cpp
  cache.Initialize(
    {.Name = "Test", .ObjectSize = 64, .Magazines = &memory.Magazines},
    memory.Cache
  );
  ```

  Positional brace initializers stay on one line when they fit
  (`Allocation {page, order}`), and otherwise take one element per line the
  same way.

### Blank lines between kinds of statement

Statements that do the same kind of thing are grouped. A blank line separates
one kind from the next: declarations, a run of checks, a run of updates to an
object, a call that does the work, a control statement, a `return`.

```cpp
Expect(widget->Magic == 0x5749'4447);
Expect(widget->Uses == 1);

widgets[index] = widget;
```

not

```cpp
Expect(widget->Magic == 0x5749'4447);
Expect(widget->Uses == 1);
widgets[index] = widget;
```

- A run of checks (`Expect`, `Assert`, `ExpectPanic`) always has a blank line
  before and after it, except at the start or end of a block. A single check
  between two actions is a run of its own:

  ```cpp
  lock.Lock();

  Expect(!Arch::AreInterruptsEnabled());

  lock.Unlock();
  ```

- `if`, `for`, `while` and `switch` statements always have a blank line before
  and after them, except at the start or end of a block.
- A `return` gets a blank line before it unless it is the only statement in its
  block.
- Never put a blank line right after an opening brace or right before a closing
  one.

```cpp
CPUPages& cpu = GetCurrentCPUPages();
SpinlockGuard guard(cpu.Lock);
UInt32 zone = IndexOf(page->Zone);

Push(cpu, *page);

if (cpu.Counts[zone] > HighWatermark) {
  Flush(cpu, zone, BatchSize);
}
```

### Multi-line conditions

A condition that fits on one line stays on one line. Otherwise, open the
parenthesis at the end of the line, put each operand on its own line indented
one level, keep the operator at the end of the line, and close with `) {` on a
line of its own:

```cpp
if (
  objects >= MinimumObjectsPerSlab &&
  waste * WasteDivisor <= slabBytes
) {
```

A nested group opens its parenthesis at the end of a line and closes it on a
line of its own:

```cpp
if (
  page.Owner == this && (
    page.IsAllocated() || page.Has(Page::Cached)
  )
) {
```

A condition with a single operand that doesn't fit uses the same layout. Break
a long expression before a `.`, never by splitting a short argument list across
lines:

```cpp
if (
  owned[GetFrame(memory.Allocator, page).GetValue()]
    .exchange(true)
) {
```

not

```cpp
if (owned[GetFrame(memory.Allocator, page).GetValue()].exchange(
      true
    )) {
```

The same layout applies to `else if` and `while`, and to a `for` header that
doesn't fit, with each clause on its own line:

```cpp
for (
  const Magazine* magazine = FullMagazines;
  magazine != nullptr;
  magazine = magazine->Next
) {
```

### Other long lines

- Calls and declarations that don't fit put one argument per line, with the
  closing parenthesis on its own line:

  ```cpp
  ForEachUncoveredRange(
    usable,
    excluded,
    [&](PageFrameNumber start, PageFrameNumber end) {
      AddFreeRange(start, end);
    }
  );
  ```

- A long ternary puts `?` and `:` at the start of their lines:

  ```cpp
  Page* page = order == 0
    ? Pages->AllocatePage()
    : Pages->GetAllocator().AllocatePages(order);
  ```

- A long assignment breaks after the `=`:

  ```cpp
  PageFrameNumber frame =
    Pages->GetAllocator().GetDatabase().GetFrame(*page);
  ```

- A long chain of calls breaks before a `.` and indents the continuation one
  level, never by splitting a short argument list:

  ```cpp
  PhysicalAddress start = allocator.GetDatabase().GetFrame(*first)
    .ToAddress();
  ```

  not

  ```cpp
  PhysicalAddress start = allocator.GetDatabase().GetFrame(
    *first
  ).ToAddress();
  ```

## Control flow

### No fall-through after a guard

When an `if` ends in an exit (`Panic`, `return`, `continue`, `break`,
`Q_TRAP`), the rest of the block goes in its `else`. This makes it visible that
earlier code can stop the rest from running.

```cpp
if (usable.GetCount() == 0) {
  Panic("PageAllocator: the boot memory map has no usable memory");
} else {
  PageFrameNumber frameEnd = usable[usable.GetCount() - 1].End;
  ...
}
```

Guards in a row become one `if` / `else if` / `else` chain, not nested
`else { if ... }`:

```cpp
if (page == nullptr) {
  Panic("PageCache::FreePage: the page is null");
} else if (!page->IsAllocated() || page->Order != 0) {
  Panic("PageCache::FreePage: not an allocated single page");
} else {
  ...
}
```

Once the rest is in the `else`, don't leave a dead `return;` or `continue;` at
the end of a branch.

### Debug-only checks

Use `if constexpr (IsDebugBuild)` from `Debug.hpp`, not `#if`, so both paths
keep compiling. `IsDebugBuild` follows `QUANTUM_DEBUG`, which Debug builds and
every host test build define.

## Language use

- Freestanding C++20: no exceptions, no RTTI, no standard library in the kernel.
  The headers of `Core` stand in for it: `Types.hpp`, `Utility.hpp` (`Move`,
  `Forward`) and `TypeTraits.hpp`.
- The kernel runs no global constructors; the linker script checks that
  `.init_array` is empty. Global kernel objects must be constant-initialized.
  Their destructors never run either. Programs may have global constructors, but
  no destructors run at their end.
- A global object that other code uses is declared `extern` in a header and used
  directly: `KernelHeap.Allocate(bytes)`, `KernelClock.Sleep(10)`. Don't add a
  getter that only returns it (`GetKernelHeap()`) or free functions that only
  forward to it (`AllocateMemory()`, `Sleep()`).
- State with functions around it is a class with an instance, not a namespace
  of free functions over file-local variables.
- Hardware outside the processor is a `Device`. Its driver is named after the
  hardware (`Intel8254Device`, `VGADevice`), extends the class for what the
  device does (`TimerDevice`, `OutputDevice`), and is built from what tells one
  device from another (`NS16550Device(name, basePort)`), with a `constexpr`
  constructor so that global devices stay constant-initialized. Portable code
  never names a driver, its interrupt line or its registers: whoever needs a
  device gets it as a parameter, and `Main` finds it with `KernelDevices`.
- A device knows only its hardware. What the kernel makes of that is a class of
  its own that listens to the device: `KeyboardInput` to each `KeyboardDevice`,
  `Clock` to its `TimerDevice`.
- Use an interface when the implementation is chosen at run time
  (`IOutputSink`, `IInterruptHandler`, `IRunnable`). Devices are, too. When it
  is chosen at build time, as the processor's code is (`PageTable`,
  `ThreadContext`), write a plain class with no virtual functions. Hot paths
  (the allocators) get neither. Share code between related classes with a base
  class whose destructor is protected and non-virtual (`AddressSpace`, which
  `KernelAddressSpace` extends).
- Don't write a list, a tree, a per-CPU array or a bit array by hand. Use
  `LinkedList`, `LinkedStack`, `BalancedTree`, `CPULocal` and `Bitmap`; a queue
  with a fixed size is a `RingBuffer`. Disable interrupts for a scope with
  `InterruptGuard`, not a save and restore pair. Wait for another thread or an
  interrupt with a `WaitQueue` or a `Semaphore`, not a loop that polls.
- Pass text that need not end with a null character as a `StringView`. Keep an
  object that counts its references alive with a `Reference`, and never call
  `AddReference()` and `ReleaseReference()` by hand. Code that a program can
  reach allocates with `new (std::nothrow)`, since plain `new` panics when
  memory runs out.
- Hold a `Spinlock` only for a few instructions. Data that only threads use, and
  that takes longer to work on, gets a `Mutex`. Hold either for a scope with its
  guard (`SpinlockGuard`, `MutexGuard`).
- Fallible operations return `Result<ValueType, ErrorType>`. Broken invariants
  `Panic`.
- Don't use compiler builtins (`__builtin_...`, `__atomic_...`) directly. Each
  one is wrapped once, under a name of our own, in the header it belongs to:
  `VariableArguments.hpp` (`VariableArguments`, `VA_ARG(list, int)`),
  `Atomic.hpp` (`AtomicLoad(Count, MemoryOrder::Relaxed)`), `Utility.hpp`
  (`CopyMemory`), `TypeTraits.hpp` and `Macros.hpp` (`Q_TRAP`). Add a wrapper
  if there is none.
- Mark functions whose result must not be ignored `[[nodiscard]]`, getters
  included.
- `auto` is for when the type is already written on the same line (a cast) and
  for lambdas. Otherwise, write the type.
- Use C++ casts (`static_cast`, `reinterpret_cast`), never C-style casts. To
  discard a value, use `static_cast<void>(...)`.

## Documentation

- Doxygen `/** ... */` blocks, never `///`. The opening and closing lines stand
  alone, even when the text is a single line:

  ```cpp
  /**
   * @brief A page fault, as the arch code decoded it.
   */
  ```

  not

  ```cpp
  /** @brief A page fault, as the arch code decoded it. */
  ```
- Tag order: `@brief`, `@details`, then `@tparam` / `@param` / `@return`. File
  headers use `@file`, `@brief`, `@author`, `@copyright`.
- No blank lines between tags. Continuation lines line up after the tag text;
  for `@param` and `@tparam`, under the description, past the parameter name:

  ```cpp
  * @param informationAddress The physical address of the Multiboot2 boot
  *                           information.
  ```
- Text that would take more than three lines that way starts on the line after
  its tag instead, indented two spaces past the `@`. Every other tag in that
  comment block then does the same, file headers included, unless its text fits
  on the tag's line. Separate paragraphs with a blank ` *` line:

  ```cpp
  /**
   * @brief Allocates a block of memory.
   * @details
   *   The general way to get memory whose size is known only at run time. The
   *   block stays allocated until it is passed to @ref Free. It is contiguous
   *   in physical memory as well as in virtual memory, and its contents are
   *   undefined: initialize it before reading it.
   *
   *   The largest possible block is 4 MiB.
   * @param bytes
   *   The number of bytes needed. A request for 0 bytes still returns a block,
   *   which must be freed like any other.
   * @return The first byte of the block, or `nullptr` if out of memory.
   */
  ```
- Anything longer than the brief goes in an explicit `@details`, never as bare
  prose after a blank line.
- Write for a reader who doesn't know other systems. Say what a thing does, not
  which function elsewhere it resembles ("the kernel's `kmalloc`"). For a
  function other code calls, cover what a caller needs: who owns the result, its
  limits, edge cases such as 0 or `nullptr`, and what panics.
- Name our own classes, functions, members, enum values, variables and macros in
  doc text with `@ref`, without `()`: `@ref HandleInterrupt`, not
  `` `HandleInterrupt()` ``. Qualify a name as far as Doxygen needs to find it:
  - A file header is outside every namespace: `@ref Kernel::PageAllocator`.
  - A value of an `enum class` needs its enum: `@ref MemoryZone::DMA`.
  - Never `@ref` a name through `Arch::`; Doxygen can't link it. Portable code
    says it in words ("the arch mapping area"). Code for one architecture names
    it: `@ref Kernel::Arch::x86::InitializeCPU`.
  - Don't put a `:` right after the name; Doxygen reads it as part of the name.
- Other code in doc text is in backticks: parameter names when they mean the
  parameter, C++ values (`true`, `nullptr`), expressions (`2^order`,
  `zone.Lock`), standard library names, instructions and registers, assembly
  labels, file paths. The `@file` path and the name right after `@param` are
  not.
- Document declarations in headers. A `.cpp` documents only its own file-local
  code. `TEST` cases get no doc block.
- Comments inside code use `//`, in full sentences that end with a period. They
  explain why, not what.

## Assembly

- Intel syntax everywhere: `.asm` files start with `.intel_syntax noprefix` and
  use clang's integrated assembler, not NASM. C++ inline assembly is Intel too
  (`-masm=intel`).
- `.asm` files go through the C preprocessor (`-x assembler-with-cpp`).
- Constants are `.set` with PascalCase names. Labels are PascalCase. Comments
  are `//`.
- Instructions are indented 2 spaces under their label.

## CMake and scripts

- CMake: lowercase commands; PascalCase variables and functions
  (`KernelMemorySources`, `AddKernelTarget`). A function's parsed arguments use
  the `Argument` prefix.
- Shell scripts: bash with `set -euo pipefail`, PascalCase variables and
  functions. The usage comment at the top is what `--help` prints.

## Tests

- Host tests live in `Source/System/Kernel/Testing/`: `Framework/` for the test
  framework, `Host/` for the tests, and `Host/Fakes/` for host versions of
  architecture code.
- Tests include through the kernel's roots: `<Testing/Framework/Test.hpp>`.
- A test is `TEST(DescriptiveName) { ... }`. Checks are made with `Expect(...)`
  (records a failure and carries on), `Assert(...)` (records a failure and ends
  the test) and `ExpectPanic(...)`.

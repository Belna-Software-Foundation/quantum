/**
 * @file System/Kernel/Interrupts/InterruptDispatcher.cpp
 * @brief Implements the table of handlers for the interrupt controller's lines.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>
#include <Sync/Atomic.hpp>
#include <Sync/InterruptGuard.hpp>

namespace Kernel {
  InterruptDispatcher KernelInterrupts;

  void InterruptDispatcher::SetHandler(
    UInt32 line,
    IInterruptHandler& handler
  ) {
    InterruptGuard guard;
    Line& entry = GetLine(line);

    if (entry.Handler != nullptr) {
      Panic("InterruptDispatcher::SetHandler: the line has a handler");
    } else {
      entry.Handler = &handler;

      Arch::KernelInterruptController.Unmask(line);
    }
  }

  void InterruptDispatcher::ClearHandler(UInt32 line) {
    InterruptGuard guard;
    Line& entry = GetLine(line);

    if (entry.Handler == nullptr) {
      Panic("InterruptDispatcher::ClearHandler: the line has no handler");
    } else {
      Arch::KernelInterruptController.Mask(line);

      entry.Handler = nullptr;
    }
  }

  bool InterruptDispatcher::HasHandler(UInt32 line) const {
    return GetLine(line).Handler != nullptr;
  }

  void InterruptDispatcher::Dispatch(UInt32 line) {
    Line& entry = GetLine(line);

    if (entry.Handler == nullptr) {
      AtomicAdd(UnhandledCount, 1, MemoryOrder::Relaxed);
    } else {
      entry.Handler->HandleInterrupt();
      AtomicAdd(entry.HandledCount, 1, MemoryOrder::Relaxed);
    }
  }

  Size InterruptDispatcher::GetHandledCount(UInt32 line) const {
    return AtomicLoad(GetLine(line).HandledCount, MemoryOrder::Relaxed);
  }

  Size InterruptDispatcher::GetUnhandledCount() const {
    return AtomicLoad(UnhandledCount, MemoryOrder::Relaxed);
  }

  InterruptDispatcher::Line& InterruptDispatcher::GetLine(UInt32 line) {
    if (line >= LineCount) {
      Panic("InterruptDispatcher: no such interrupt line");
    } else {
      return Lines[line];
    }
  }

  const InterruptDispatcher::Line& InterruptDispatcher::GetLine(
    UInt32 line
  ) const {
    if (line >= LineCount) {
      Panic("InterruptDispatcher: no such interrupt line");
    } else {
      return Lines[line];
    }
  }
}

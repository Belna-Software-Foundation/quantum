/**
 * @file System/Kernel/Interrupts/InterruptDispatcher.cpp
 * @brief Implements the table of handlers for the interrupt controller's lines.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Atomic.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel {
  InterruptDispatcher KernelInterrupts;

  void InterruptDispatcher::Start(InterruptControllerDevice& controller) {
    if (Controller != nullptr) {
      Panic("InterruptDispatcher::Start: there is a controller already");
    } else if (controller.GetLineCount() > MaximumLineCount) {
      Panic("InterruptDispatcher::Start: the controller has too many lines");
    } else if (!controller.Start()) {
      Panic("InterruptDispatcher::Start: the controller does not work");
    } else {
      Controller = &controller;
      LineCount = controller.GetLineCount();
    }
  }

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

      Controller->Unmask(line);
    }
  }

  void InterruptDispatcher::ClearHandler(UInt32 line) {
    InterruptGuard guard;
    Line& entry = GetLine(line);

    if (entry.Handler == nullptr) {
      Panic("InterruptDispatcher::ClearHandler: the line has no handler");
    } else {
      Controller->Mask(line);

      entry.Handler = nullptr;
    }
  }

  bool InterruptDispatcher::HasHandler(UInt32 line) const {
    return GetLine(line).Handler != nullptr;
  }

  void InterruptDispatcher::HandleInterrupt(UInt32 line) {
    Line& entry = GetLine(line);

    if (!Controller->BeginInterrupt(line)) {
      AtomicAdd(SpuriousCount, 1, MemoryOrder::Relaxed);
    } else {
      if (entry.Handler == nullptr) {
        AtomicAdd(UnhandledCount, 1, MemoryOrder::Relaxed);
      } else {
        entry.Handler->HandleInterrupt();
        AtomicAdd(entry.HandledCount, 1, MemoryOrder::Relaxed);
      }

      Controller->EndInterrupt(line);

      // This may switch threads and not return for a long time, so it comes
      // after the controller knows that the interrupt is handled.
      KernelScheduler.HandleInterruptEnd();
    }
  }

  Size InterruptDispatcher::GetHandledCount(UInt32 line) const {
    return AtomicLoad(GetLine(line).HandledCount, MemoryOrder::Relaxed);
  }

  Size InterruptDispatcher::GetUnhandledCount() const {
    return AtomicLoad(UnhandledCount, MemoryOrder::Relaxed);
  }

  Size InterruptDispatcher::GetSpuriousCount() const {
    return AtomicLoad(SpuriousCount, MemoryOrder::Relaxed);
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

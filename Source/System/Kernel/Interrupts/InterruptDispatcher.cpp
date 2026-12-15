/**
 * @file System/Kernel/Interrupts/InterruptDispatcher.cpp
 * @brief Implements the table of handlers for the interrupt controller's lines.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>

namespace Kernel {
  void InterruptDispatcher::SetHandler(
    UInt32 line,
    InterruptHandler handler,
    void* context
  ) {
    Line& entry = GetLine(line);

    if (handler == nullptr) {
      Panic("InterruptDispatcher::SetHandler: the handler is null");
    } else if (entry.Handler != nullptr) {
      Panic("InterruptDispatcher::SetHandler: the line has a handler");
    } else {
      entry.Handler = handler;
      entry.Context = context;
    }
  }

  void InterruptDispatcher::ClearHandler(UInt32 line) {
    Line& entry = GetLine(line);

    if (entry.Handler == nullptr) {
      Panic("InterruptDispatcher::ClearHandler: the line has no handler");
    } else {
      entry.Handler = nullptr;
      entry.Context = nullptr;
    }
  }

  bool InterruptDispatcher::HasHandler(UInt32 line) const {
    return GetLine(line).Handler != nullptr;
  }

  void InterruptDispatcher::Dispatch(UInt32 line) {
    Line& entry = GetLine(line);

    if (entry.Handler == nullptr) {
      __atomic_add_fetch(&UnhandledCount, 1, __ATOMIC_RELAXED);
    } else {
      entry.Handler(entry.Context);
      __atomic_add_fetch(&entry.HandledCount, 1, __ATOMIC_RELAXED);
    }
  }

  Size InterruptDispatcher::GetHandledCount(UInt32 line) const {
    return __atomic_load_n(&GetLine(line).HandledCount, __ATOMIC_RELAXED);
  }

  Size InterruptDispatcher::GetUnhandledCount() const {
    return __atomic_load_n(&UnhandledCount, __ATOMIC_RELAXED);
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

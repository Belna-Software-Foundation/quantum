/**
 * @file System/Kernel/Interrupts/Interrupts.cpp
 * @brief Implements the kernel's interrupt handlers: setting them, and the
 *        entry the arch code calls.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Interrupts/Interrupts.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The kernel's interrupt handlers.
     * @details Constant initialized: no constructor runs for globals.
     */
    InterruptDispatcher Interrupts;
  }

  void InitializeInterrupts() {
    Arch::InitializeInterrupts();
  }

  void SetInterruptHandler(
    UInt32 line,
    InterruptHandler handler,
    void* context
  ) {
    bool wereEnabled = Arch::SaveAndDisableInterrupts();

    Interrupts.SetHandler(line, handler, context);
    Arch::UnmaskInterrupt(line);
    Arch::RestoreInterrupts(wereEnabled);
  }

  void ClearInterruptHandler(UInt32 line) {
    bool wereEnabled = Arch::SaveAndDisableInterrupts();

    Arch::MaskInterrupt(line);
    Interrupts.ClearHandler(line);
    Arch::RestoreInterrupts(wereEnabled);
  }

  void HandleInterruptLine(UInt32 line) {
    Interrupts.Dispatch(line);
  }

  const InterruptDispatcher& GetInterruptDispatcher() {
    return Interrupts;
  }
}

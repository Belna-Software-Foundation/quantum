/**
 * @file System/Kernel/Testing/Host/Fakes/InterruptController.cpp
 * @brief Implements the host fake of the x86 interrupt controller.
 * @details Keeps which lines are masked, but there is no hardware behind it:
 *          a test raises a line by calling
 *          @ref Kernel::Arch::x86::InterruptController::HandleInterrupt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/Interrupts/InterruptController.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Panic.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel::Arch::x86 {
  InterruptController KernelInterruptController;

  void InterruptController::Initialize() {
    MaskedLines = 0xFFFF & ~(1 << CascadeLine);
    SpuriousInterrupts = 0;
  }

  void InterruptController::Mask(UInt32 line) {
    SetLineMasked(line, true);
  }

  void InterruptController::Unmask(UInt32 line) {
    SetLineMasked(line, false);
  }

  void InterruptController::HandleInterrupt(UInt32 line) {
    KernelInterrupts.Dispatch(line);
    KernelScheduler.HandleInterruptEnd();
  }

  void InterruptController::SetLineMasked(UInt32 line, bool masked) {
    if (line >= LineCount) {
      Panic("InterruptController: no such interrupt line");
    } else {
      UInt16 bit = static_cast<UInt16>(1 << line);

      MaskedLines = masked
        ? static_cast<UInt16>(MaskedLines | bit)
        : static_cast<UInt16>(MaskedLines & ~bit);
    }
  }
}

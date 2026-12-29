/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Interrupts.cpp
 * @brief Implements i586 interrupt entry: sends each vector to its handler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Interrupts/Exceptions.hpp>
#include <Arch/x86/i586/Interrupts/Interrupts.hpp>
#include <Arch/x86/Interrupts/InterruptController.hpp>

namespace Kernel::Arch::x86 {
  static_assert(
    InterruptController::FirstVector == ExceptionVectorCount &&
    InterruptController::FirstVector + InterruptController::LineCount ==
      InterruptEntryCount,
    "Interrupts.asm has an entry for each exception and each line"
  );

  void HandleInterrupt(InterruptFrame& frame) {
    if (frame.Vector < ExceptionVectorCount) {
      HandleException(frame);
    } else {
      KernelInterruptController.HandleInterrupt(
        frame.Vector - InterruptController::FirstVector
      );
    }
  }
}

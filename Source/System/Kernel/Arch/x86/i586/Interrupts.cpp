/**
 * @file System/Kernel/Arch/x86/i586/Interrupts.cpp
 * @brief Implements i586 interrupt entry: sends each vector to its handler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/HardwareInterrupts.hpp>
#include <Arch/x86/Interrupts.hpp>
#include <Arch/x86/i586/Exceptions.hpp>
#include <Arch/x86/i586/Interrupts.hpp>

namespace Kernel::Arch::x86 {
  static_assert(
    FirstInterruptLineVector == ExceptionVectorCount &&
    FirstInterruptLineVector + InterruptLineCount == InterruptEntryCount,
    "Interrupts.asm has an entry for each exception and each line"
  );

  void HandleInterrupt(InterruptFrame& frame) {
    if (frame.Vector < ExceptionVectorCount) {
      HandleException(frame);
    } else {
      HandleHardwareInterrupt(frame.Vector - FirstInterruptLineVector);
    }
  }
}

/**
 * @file System/Kernel/Arch/x86/HardwareInterrupts.hpp
 * @brief Declares the handling of an interrupt from the interrupt controller.
 * @details x86-internal: the interrupt entry code calls it.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The vector of interrupt line 0; line `n` is vector 32 + `n`.
   */
  inline constexpr UInt32 FirstInterruptLineVector = 32;

  /**
   * @brief Handles an interrupt from a line of the interrupt controller.
   * @details Ignores a spurious interrupt on line 7 or 15. Otherwise calls
   *          @ref Kernel::HandleInterruptLine, then tells the controller the
   *          interrupt is done. Runs with interrupts disabled.
   * @param line The line.
   */
  void HandleHardwareInterrupt(UInt32 line);

  /**
   * @brief Counts the spurious interrupts ignored so far.
   * @return The count.
   */
  [[nodiscard]] Size GetSpuriousInterruptCount();
}

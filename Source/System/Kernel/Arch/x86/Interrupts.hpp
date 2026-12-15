/**
 * @file System/Kernel/Arch/x86/Interrupts.hpp
 * @brief Declares the interrupt controller: the two cascaded 8259 PICs.
 * @details Portable code sets handlers through
 *          @ref Kernel::SetInterruptHandler, which masks and unmasks lines
 *          here.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The number of interrupt lines: 8 on each PIC.
   */
  inline constexpr UInt32 InterruptLineCount = 16;

  /**
   * @brief Programs both PICs and masks every line.
   * @details Moves the lines to vectors 32 to 47; the BIOS leaves them on 8
   *          to 15, where they would look like CPU exceptions. Call once,
   *          with interrupts disabled, after @ref InitializeCPU.
   */
  void InitializeInterrupts();

  /**
   * @brief Stops a line from interrupting the processor.
   * @details Panics if `line` is not below @ref InterruptLineCount.
   * @param line The line.
   */
  void MaskInterrupt(UInt32 line);

  /**
   * @brief Lets a line interrupt the processor.
   * @details Panics if `line` is not below @ref InterruptLineCount.
   * @param line The line.
   */
  void UnmaskInterrupt(UInt32 line);
}

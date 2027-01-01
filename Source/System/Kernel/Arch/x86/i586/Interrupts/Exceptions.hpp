/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Exceptions.hpp
 * @brief Declares i586 CPU exception handling.
 * @details x86-internal: portable code calls
 *          @ref Kernel::Arch::x86::InitializeCPU, and page faults reach it
 *          through @ref Kernel::HandlePageFault.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/i586/Interrupts/Interrupts.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The non-maskable interrupt, which reports broken hardware.
   */
  inline constexpr UInt32 NonMaskableInterruptVector = 2;

  /**
   * @brief The breakpoint exception (`INT3`).
   */
  inline constexpr UInt32 BreakpointVector = 3;

  /**
   * @brief The double fault exception.
   */
  inline constexpr UInt32 DoubleFaultVector = 8;

  /**
   * @brief The page fault exception.
   */
  inline constexpr UInt32 PageFaultVector = 14;

  /**
   * @brief The machine check exception, which reports broken hardware.
   */
  inline constexpr UInt32 MachineCheckVector = 18;

  extern "C" {
    /**
     * @brief The double fault task's entry point, from `Interrupts.asm`.
     * @details Runs on its own stack and calls @ref HandleDoubleFault.
     */
    void DoubleFaultEntry();

    /**
     * @brief Reports a double fault and panics, called by the double fault
     *        task.
     * @details The interrupted registers are in @ref GetTaskState. The
     *          processor does not promise the saved `EIP` is exact.
     * @param errorCode The error code; always 0.
     */
    [[noreturn]] void HandleDoubleFault(UInt32 errorCode);
  }

  /**
   * @brief Handles a CPU exception, called by @ref HandleInterrupt.
   * @details
   *   Resumes after a breakpoint and after a page fault that
   *   @ref Kernel::HandlePageFault resolved. Any other exception ends the
   *   program, if a program caused it, and does not return. In the kernel, it
   *   is reported with the processor state, then panics. An exception while
   *   handling another halts after a short report.
   * @param frame The saved registers; changes are restored on return.
   */
  void HandleException(InterruptFrame& frame);

  /**
   * @brief Checks that an exception reaches its handler and returns with the
   *        registers intact, by running `INT3`.
   * @details Panics if the check fails. Debug builds run it from
   *          @ref InitializeCPU.
   */
  void CheckExceptions();
}

/**
 * @file System/Kernel/Arch/x86/i586/Exceptions.hpp
 * @brief i586 CPU exception handling: the frame the entry code saves, and
 *        the handlers it calls.
 * @details x86-internal: portable code calls `Arch::InitializeCpu()`, and
 *          page faults reach it through `Kernel::HandlePageFault()`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /** @brief The number of vectors the processor reserves for exceptions. */
  inline constexpr UInt32 ExceptionVectorCount = 32;

  /** @brief The breakpoint exception (`INT3`). */
  inline constexpr UInt32 BreakpointVector = 3;

  /** @brief The double fault exception. */
  inline constexpr UInt32 DoubleFaultVector = 8;

  /** @brief The page fault exception. */
  inline constexpr UInt32 PageFaultVector = 14;

  /**
   * @brief The registers `Exceptions.asm` saves on the stack, lowest address
   *        first.
   * @details The processor pushes the last three fields. For an exception
   *          in the kernel it pushes no stack pointer: the interrupted code's
   *          `ESP` is the address just past `EFlags`.
   */
  struct ExceptionFrame {
      /**
       * @brief The interrupted code's segment registers; only the low 16
       *        bits are meaningful.
       */
      UInt32 Gs;

      /** @copydoc Gs */
      UInt32 Fs;

      /** @copydoc Gs */
      UInt32 Es;

      /** @copydoc Gs */
      UInt32 Ds;

      /** @brief The interrupted code's general registers. */
      UInt32 Edi;

      /** @copydoc Edi */
      UInt32 Esi;

      /** @copydoc Edi */
      UInt32 Ebp;

      /**
       * @brief The stack pointer `PUSHAD` saw, inside the entry code; not
       *        the interrupted code's.
       */
      UInt32 EntryEsp;

      /** @copydoc Edi */
      UInt32 Ebx;

      /** @copydoc Edi */
      UInt32 Edx;

      /** @copydoc Edi */
      UInt32 Ecx;

      /** @copydoc Edi */
      UInt32 Eax;

      /** @brief The exception's vector. */
      UInt32 Vector;

      /** @brief The processor's error code, or 0 if it pushes none. */
      UInt32 ErrorCode;

      /**
       * @brief Where the interrupted code resumes: the faulting instruction
       *        for a fault, the next one for a trap.
       */
      UInt32 Eip;

      /**
       * @brief The interrupted code's code segment; only the low 16 bits
       *        are meaningful.
       */
      UInt32 Cs;

      /** @brief The interrupted code's flags. */
      UInt32 EFlags;
  };

  extern "C" {
    /**
     * @brief The entry point for each exception vector, from
     *        `Exceptions.asm`.
     */
    extern const UIntPtr ExceptionEntries[ExceptionVectorCount];

    /**
     * @brief The double fault task's entry point, from `Exceptions.asm`.
     * @details Runs on its own stack and calls `HandleDoubleFault()`.
     */
    void DoubleFaultEntry();

    /**
     * @brief Handles an exception, called by the entry code.
     * @details Resumes after a breakpoint and after a page fault that
     *          `Kernel::HandlePageFault()` resolved. Any other exception is
     *          reported with the processor state, then panics. An exception
     *          while handling another halts after a short report.
     * @param frame The saved registers; changes are restored on return.
     */
    void HandleException(ExceptionFrame& frame);

    /**
     * @brief Reports a double fault and panics, called by the double fault
     *        task.
     * @details The interrupted registers are in `GetTaskState()`. The
     *          processor does not promise the saved `EIP` is exact.
     * @param errorCode The error code; always 0.
     */
    [[noreturn]] void HandleDoubleFault(UInt32 errorCode);
  }

  /**
   * @brief Checks that an exception reaches its handler and returns with the
   *        registers intact, by running `INT3`.
   * @details Panics if the check fails. Debug builds run it from
   *          `InitializeCpu()`.
   */
  void CheckExceptions();
}

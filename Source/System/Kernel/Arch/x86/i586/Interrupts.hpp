/**
 * @file System/Kernel/Arch/x86/i586/Interrupts.hpp
 * @brief i586 interrupt entry: the frame the entry code saves, and the
 *        function it calls for every vector.
 * @details x86-internal.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /** @brief The number of vectors the processor reserves for exceptions. */
  inline constexpr UInt32 ExceptionVectorCount = 32;

  /**
   * @brief The number of vectors with an entry point: the exceptions, then
   *        the interrupt controller's lines.
   */
  inline constexpr UInt32 InterruptEntryCount = 48;

  /**
   * @brief The registers `Interrupts.asm` saves on the stack, lowest address
   *        first.
   * @details The processor pushes the last three fields. For an interrupt
   *          of kernel code it pushes no stack pointer: the interrupted code's
   *          `ESP` is the address just past `EFlags`.
   */
  struct InterruptFrame {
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

      /** @brief The interrupt's vector. */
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
     * @brief The entry point for each vector below `InterruptEntryCount`,
     *        from `Interrupts.asm`.
     */
    extern const UIntPtr InterruptEntries[InterruptEntryCount];

    /**
     * @brief Handles an interrupt, called by the entry code: exceptions go
     *        to `HandleException()`, the controller's lines to
     *        `HandleHardwareInterrupt()`.
     * @param frame The saved registers; changes are restored on return.
     */
    void HandleInterrupt(InterruptFrame& frame);
  }
}

/**
 * @file System/Kernel/Arch/x86/i586/Interrupts/Interrupts.hpp
 * @brief Declares i586 interrupt entry: the frame the entry code saves, and the
 *        function it calls for every vector.
 * @details x86-internal.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The number of vectors the processor reserves for exceptions.
   */
  inline constexpr UInt32 ExceptionVectorCount = 32;

  /**
   * @brief The vector programs raise with `INT` to make a system call.
   */
  inline constexpr UInt32 SystemCallVector = 48;

  /**
   * @brief The number of vectors with an entry point: the exceptions, then
   *        the interrupt controller's lines and the system call.
   */
  inline constexpr UInt32 InterruptEntryCount = 49;

  /**
   * @brief
   *   The registers of the interrupted code, as `Interrupts.asm` saves them on
   *   the stack; lowest address first.
   * @details
   *   The frame is built from the top down. The processor pushes @ref EFlags,
   *   @ref CS and @ref EIP, and for some exceptions an error code. The vector's
   *   entry pushes a 0 where the processor pushed no error code, then the
   *   vector. `InterruptCommon` saves the general registers with `PUSHAD` and
   *   stores the segment registers below them. On the way out it reloads every
   *   register from the frame, so a handler that changes a field changes the
   *   interrupted code's register; @ref EntryESP, @ref Vector and
   *   @ref ErrorCode are dropped instead. A segment selector takes a 32-bit
   *   slot, of which only the low 16 bits are meaningful. For an interrupt of
   *   kernel code the processor pushes no stack pointer: the interrupted code's
   *   `ESP` is the address just past @ref EFlags. For user code it does; see
   *   @ref UserInterruptFrame.
   */
  struct InterruptFrame {
      /**
       * @brief The interrupted code's `GS` segment selector.
       */
      UInt32 GS;

      /**
       * @brief The interrupted code's `FS` segment selector.
       */
      UInt32 FS;

      /**
       * @brief The interrupted code's `ES` segment selector.
       */
      UInt32 ES;

      /**
       * @brief The interrupted code's `DS` segment selector.
       * @details The entry code loads the kernel's data segment into `DS`
       *          and `ES` before it calls the handler.
       */
      UInt32 DS;

      /**
       * @brief The interrupted code's `EDI` register.
       */
      UInt32 EDI;

      /**
       * @brief The interrupted code's `ESI` register.
       */
      UInt32 ESI;

      /**
       * @brief The interrupted code's `EBP` register, by convention its
       *        frame pointer.
       */
      UInt32 EBP;

      /**
       * @brief The stack pointer `PUSHAD` saved: the address of @ref Vector,
       *        inside what the entry code pushed.
       * @details Not the interrupted code's stack pointer. `POPAD` skips it,
       *          so changing it has no effect.
       */
      UInt32 EntryESP;

      /**
       * @brief The interrupted code's `EBX` register.
       */
      UInt32 EBX;

      /**
       * @brief The interrupted code's `EDX` register.
       */
      UInt32 EDX;

      /**
       * @brief The interrupted code's `ECX` register.
       */
      UInt32 ECX;

      /**
       * @brief The interrupted code's `EAX` register.
       */
      UInt32 EAX;

      /**
       * @brief The interrupt's vector: 0 to 31 for a CPU exception, 32 to 47
       *        for the interrupt controller's lines 0 to 15, 48 for a system
       *        call.
       * @details Pushed by the vector's entry in `Interrupts.asm`.
       */
      UInt32 Vector;

      /**
       * @brief The error code the processor pushed for the exception, or 0
       *        where it pushes none.
       * @details Only exceptions 8, 10 to 14, 17, 21, 29 and 30 have one;
       *          what it means depends on the exception.
       */
      UInt32 ErrorCode;

      /**
       * @brief Where the interrupted code resumes.
       * @details The faulting instruction for a fault, so that it runs
       *          again; the next instruction for a trap or a hardware
       *          interrupt.
       */
      UInt32 EIP;

      /**
       * @brief The interrupted code's code segment selector.
       * @details Its low two bits are the ring the code was running in.
       */
      UInt32 CS;

      /**
       * @brief The interrupted code's `EFLAGS` register, as it was before
       *        the interrupt.
       * @details The processor clears `IF` only after saving the flags, so
       *          `IF` here tells whether the interrupted code had interrupts
       *          enabled.
       */
      UInt32 EFlags;

      /**
       * @brief Tells whether the interrupt was in user code.
       * @return `true` if it was; the frame is then a @ref UserInterruptFrame.
       */
      [[nodiscard]] bool IsFromUserMode() const {
        return (CS & UserRing) == UserRing;
      }
  };

  /**
   * @brief The registers of interrupted user code.
   * @details The processor changes to the thread's kernel stack first, so it
   *          pushes the user code's stack pointer before everything else.
   */
  struct UserInterruptFrame : InterruptFrame {
      /**
       * @brief The interrupted code's `ESP` register.
       */
      UInt32 ESP;

      /**
       * @brief The interrupted code's stack segment selector.
       */
      UInt32 SS;
  };

  extern "C" {
    /**
     * @brief The entry point for each vector below @ref InterruptEntryCount,
     *        from `Interrupts.asm`.
     */
    extern const UIntPtr InterruptEntries[InterruptEntryCount];

    /**
     * @brief Handles an interrupt, called by the entry code.
     * @details Exceptions go to @ref HandleException, the controller's lines to
     *          @ref InterruptController::HandleInterrupt, and system calls to
     *          @ref Kernel::HandleSystemCall.
     * @param frame The saved registers; changes are restored on return.
     */
    void HandleInterrupt(InterruptFrame& frame);
  }
}

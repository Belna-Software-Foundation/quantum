/**
 * @file System/Kernel/Arch/x86/i586/DescriptorTables.hpp
 * @brief The i586 processor's descriptor tables: the GDT, the task states
 *        and the IDT.
 * @details x86-internal: portable code calls `Arch::InitializeCpu()`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /** @brief The kernel's code segment: flat, 4 GiB, ring 0. */
  inline constexpr UInt16 KernelCodeSelector = 0x08;

  /**
   * @brief The kernel's data and stack segment: flat, 4 GiB, ring 0.
   * @details Must match `Interrupts.asm`.
   */
  inline constexpr UInt16 KernelDataSelector = 0x10;

  /** @brief The task state that `TR` holds while the kernel runs. */
  inline constexpr UInt16 TaskStateSelector = 0x18;

  /** @brief The task state a double fault switches to. */
  inline constexpr UInt16 DoubleFaultTaskSelector = 0x20;

  /**
   * @brief A 32-bit task state segment.
   * @details Each segment selector takes 32 bits here; the processor uses
   *          the low 16 and the high 16 are reserved.
   */
  struct TaskState {
      /** @brief The selector of the task this one was switched from. */
      UInt32 PreviousTask;

      /** @brief The stack pointer for ring 0. */
      UInt32 Esp0;

      /** @brief The stack segment for ring 0. */
      UInt32 Ss0;

      /** @brief The stack pointer for ring 1. */
      UInt32 Esp1;

      /** @brief The stack segment for ring 1. */
      UInt32 Ss1;

      /** @brief The stack pointer for ring 2. */
      UInt32 Esp2;

      /** @brief The stack segment for ring 2. */
      UInt32 Ss2;

      /** @brief The physical address of the task's page directory. */
      UInt32 Cr3;

      /** @brief The task's instruction pointer. */
      UInt32 Eip;

      /** @brief The task's flags. */
      UInt32 EFlags;

      /** @brief The task's general registers. */
      UInt32 Eax;

      /** @copydoc Eax */
      UInt32 Ecx;

      /** @copydoc Eax */
      UInt32 Edx;

      /** @copydoc Eax */
      UInt32 Ebx;

      /** @brief The task's stack pointer. */
      UInt32 Esp;

      /** @copydoc Eax */
      UInt32 Ebp;

      /** @copydoc Eax */
      UInt32 Esi;

      /** @copydoc Eax */
      UInt32 Edi;

      /** @brief The task's segment registers. */
      UInt32 Es;

      /** @copydoc Es */
      UInt32 Cs;

      /** @copydoc Es */
      UInt32 Ss;

      /** @copydoc Es */
      UInt32 Ds;

      /** @copydoc Es */
      UInt32 Fs;

      /** @copydoc Es */
      UInt32 Gs;

      /** @brief The task's local descriptor table selector. */
      UInt32 Ldt;

      /** @brief Bit 0 raises a debug exception on a switch to the task. */
      UInt16 Trap;

      /**
       * @brief The offset of the I/O permission bitmap; past the end of the
       *        segment for none.
       */
      UInt16 InputOutputMapBase;
  };

  static_assert(sizeof(TaskState) == 104);

  /**
   * @brief Loads this processor's GDT, segment registers, task register and
   *        IDT.
   * @details The IDT sends exceptions 0 to 31 and the interrupt
   *          controller's lines (32 to 47) to `Interrupts.asm`, except double
   *          faults, which switch to a task with its own stack, so one caused
   *          by a broken kernel stack can still be reported. Call
   *          once, after the kernel page directory is loaded: the double
   *          fault task runs on it.
   */
  void InitializeDescriptorTables();

  /**
   * @brief Returns the task state `TR` holds while the kernel runs.
   * @details When a double fault switches tasks, the processor saves the
   *          interrupted code's registers here.
   * @return The task state.
   */
  [[nodiscard]] const TaskState& GetTaskState();
}

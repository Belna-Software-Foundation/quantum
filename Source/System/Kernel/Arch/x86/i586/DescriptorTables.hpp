/**
 * @file System/Kernel/Arch/x86/i586/DescriptorTables.hpp
 * @brief Declares the i586 processor's descriptor tables: the GDT, the task
 *        states and the IDT.
 * @details x86-internal: portable code calls
 *          @ref Kernel::Arch::x86::InitializeCPU.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The kernel's code segment: flat, 4 GiB, ring 0.
   */
  inline constexpr UInt16 KernelCodeSelector = 0x08;

  /**
   * @brief The kernel's data and stack segment: flat, 4 GiB, ring 0.
   * @details Must match `Interrupts.asm`.
   */
  inline constexpr UInt16 KernelDataSelector = 0x10;

  /**
   * @brief The task state that `TR` holds while the kernel runs.
   */
  inline constexpr UInt16 TaskStateSelector = 0x18;

  /**
   * @brief The task state a double fault switches to.
   */
  inline constexpr UInt16 DoubleFaultTaskSelector = 0x20;

  /**
   * @brief The ring that programs run in, the least privileged one.
   */
  inline constexpr UInt16 UserRing = 3;

  /**
   * @brief The code segment of programs: flat, 4 GiB, ring 3.
   * @details The low two bits of a selector are a ring. What a program can
   *          reach within the segment is up to the page tables.
   */
  inline constexpr UInt16 UserCodeSelector = 0x28 | UserRing;

  /**
   * @brief The data and stack segment of programs: flat, 4 GiB, ring 3.
   */
  inline constexpr UInt16 UserDataSelector = 0x30 | UserRing;

  /**
   * @brief
   *   A 32-bit task state segment (TSS): the record the processor keeps of one
   *   hardware task.
   * @details
   *   The processor fixes the layout and uses it in two ways. When an interrupt
   *   or call gate enters a more privileged ring, it takes that ring's stack
   *   from the task state `TR` selects. When it switches tasks, it saves the
   *   running task's `EIP`, `EFLAGS`, general registers and segment registers
   *   in the old task state, then loads those, `CR3` and `LDT` from the new
   *   one. It only ever reads the ring stacks, @ref CR3, @ref LDT, @ref Trap
   *   and @ref InputOutputMapBase; whoever sets up the task fills them in. The
   *   kernel keeps two task states: the one `TR` holds while it runs, and the
   *   one a double fault switches to. Each segment selector takes 32 bits here;
   *   the processor uses the low 16 and the high 16 are reserved.
   */
  struct TaskState {
      /**
       * @brief The selector of the task that was running when the processor
       *        switched to this one.
       * @details The processor writes it when an interrupt, an exception or
       *          a `CALL` switches to this task, and sets `NT` in `EFLAGS`,
       *          so that `IRET` switches back to that task.
       */
      UInt32 PreviousTask;

      /**
       * @brief The stack pointer the processor loads when an interrupt or
       *        call gate enters ring 0 from a less privileged ring.
       * @details Taken from the task state `TR` selects at that moment.
       */
      UInt32 ESP0;

      /**
       * @brief The stack segment selector loaded together with @ref ESP0.
       */
      UInt32 SS0;

      /**
       * @brief The stack pointer loaded on entry to ring 1.
       * @details Unused: nothing runs in ring 1.
       */
      UInt32 ESP1;

      /**
       * @brief The stack segment selector loaded together with @ref ESP1.
       */
      UInt32 SS1;

      /**
       * @brief The stack pointer loaded on entry to ring 2.
       * @details Unused: nothing runs in ring 2.
       */
      UInt32 ESP2;

      /**
       * @brief The stack segment selector loaded together with @ref ESP2.
       */
      UInt32 SS2;

      /**
       * @brief The physical address of the task's page directory, loaded
       *        into `CR3` on a switch to the task.
       * @details The processor does not save `CR3` on a switch away from the
       *          task, so this holds only what was stored here by hand.
       */
      UInt32 CR3;

      /**
       * @brief The task's instruction pointer: where it starts or resumes on
       *        a switch to it.
       */
      UInt32 EIP;

      /**
       * @brief The task's `EFLAGS` register.
       */
      UInt32 EFlags;

      /**
       * @brief The task's `EAX` register.
       */
      UInt32 EAX;

      /**
       * @brief The task's `ECX` register.
       */
      UInt32 ECX;

      /**
       * @brief The task's `EDX` register.
       */
      UInt32 EDX;

      /**
       * @brief The task's `EBX` register.
       */
      UInt32 EBX;

      /**
       * @brief The task's stack pointer.
       */
      UInt32 ESP;

      /**
       * @brief The task's `EBP` register, by convention its frame pointer.
       */
      UInt32 EBP;

      /**
       * @brief The task's `ESI` register.
       */
      UInt32 ESI;

      /**
       * @brief The task's `EDI` register.
       */
      UInt32 EDI;

      /**
       * @brief The task's `ES` segment selector.
       */
      UInt32 ES;

      /**
       * @brief The task's code segment selector.
       */
      UInt32 CS;

      /**
       * @brief The task's stack segment selector.
       */
      UInt32 SS;

      /**
       * @brief The task's `DS` segment selector, its default data segment.
       */
      UInt32 DS;

      /**
       * @brief The task's `FS` segment selector.
       */
      UInt32 FS;

      /**
       * @brief The task's `GS` segment selector.
       */
      UInt32 GS;

      /**
       * @brief The selector of the task's local descriptor table, loaded on
       *        a switch to the task; zero for none.
       */
      UInt32 LDT;

      /**
       * @brief The debug trap flag: with bit 0 set, a switch to the task
       *        raises a debug exception.
       * @details The other bits are reserved.
       */
      UInt16 Trap;

      /**
       * @brief
       *   The offset from the start of the task state to the I/O permission
       *   bitmap.
       * @details
       *   The bitmap says which ports code may use when it is less privileged
       *   than `IOPL` in `EFLAGS` requires. An offset at or past the segment's
       *   limit, such as `sizeof(TaskState)`, means there is no bitmap, and
       *   such code may use no ports at all.
       */
      UInt16 InputOutputMapBase;
  };

  static_assert(sizeof(TaskState) == 104);

  /**
   * @brief
   *   Loads this processor's GDT, segment registers, task register and IDT.
   * @details
   *   The IDT sends exceptions 0 to 31 and the interrupt controller's lines (32
   *   to 47) to `Interrupts.asm`, except double faults, which switch to a task
   *   with its own stack, so one caused by a broken kernel stack can still be
   *   reported. The system call vector goes there too, and is the only one that
   *   programs may raise with an `INT` instruction.
   *
   *   Call once, after the kernel page directory is loaded: the double fault
   *   task runs on it.
   */
  void InitializeDescriptorTables();

  /**
   * @brief Sets the stack the processor switches to when something interrupts
   *        user code.
   * @param stackTop One past the highest byte of the running thread's kernel
   *                 stack.
   */
  void SetKernelStack(VirtualAddress stackTop);

  /**
   * @brief Returns the task state `TR` holds while the kernel runs.
   * @details When a double fault switches tasks, the processor saves the
   *          interrupted code's registers here.
   * @return The task state.
   */
  [[nodiscard]] const TaskState& GetTaskState();
}

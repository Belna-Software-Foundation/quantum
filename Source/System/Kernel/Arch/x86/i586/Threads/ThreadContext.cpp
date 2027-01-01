/**
 * @file System/Kernel/Arch/x86/i586/Threads/ThreadContext.cpp
 * @brief Implements the i586 thread context: a new thread's first stack frame,
 *        and the switch between stacks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/Threads/ThreadContext.hpp>

extern "C" {
  /**
   * @brief Saves the registers a function must preserve on this stack, and
   *        restores them from another, from `ThreadContext.asm`.
   * @param savedStackPointer Where to store this stack's pointer.
   * @param nextStackPointer The other stack's pointer, stored by an earlier
   *                         call.
   */
  void SwitchStacks(UIntPtr* savedStackPointer, UIntPtr nextStackPointer);
}

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief What a new thread's stack holds before it first runs: what
     *        `SwitchStacks` restores, then a call of the entry function.
     */
    struct InitialFrame {
        /**
         * @brief The value of `EDI`.
         */
        UInt32 EDI;

        /**
         * @brief The value of `ESI`.
         */
        UInt32 ESI;

        /**
         * @brief The value of `EBX`.
         */
        UInt32 EBX;

        /**
         * @brief The value of `EBP`; 0 marks the outermost function.
         */
        UInt32 EBP;

        /**
         * @brief The entry function, which `SwitchStacks` returns to.
         */
        ThreadContext::EntryFunction Entry;

        /**
         * @brief The address the entry function would return to; it doesn't.
         */
        UInt32 ReturnAddress;

        /**
         * @brief The entry function's argument.
         */
        Thread* Argument;

        /**
         * @brief Unused; keeps @ref Argument 16-byte aligned, as the compiler
         *        expects of a call's arguments.
         */
        UInt32 Padding[3];
    };

    static_assert(
      sizeof(InitialFrame) == 10 * sizeof(UInt32),
      "the frame must put the entry function's argument 16 bytes below the top"
    );
  }

  void ThreadContext::Initialize(
    VirtualAddress stackTop,
    EntryFunction entry,
    Thread& thread
  ) {
    auto* frame = stackTop.ToPointer<InitialFrame>() - 1;

    *frame = InitialFrame {
      .EDI = 0,
      .ESI = 0,
      .EBX = 0,
      .EBP = 0,
      .Entry = entry,
      .ReturnAddress = 0,
      .Argument = &thread,
      .Padding = {}
    };

    StackPointer = reinterpret_cast<UIntPtr>(frame);
    StackTop = stackTop;
  }

  void ThreadContext::SwitchTo(ThreadContext& next) {
    SetKernelStack(next.StackTop);
    SwitchStacks(&StackPointer, next.StackPointer);
  }
}

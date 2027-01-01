/**
 * @file System/Kernel/Arch/x86/Threads/ThreadContext.hpp
 * @brief Declares the saved state of a thread that is not running, and the
 *        switch from one thread to another.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel {
  class Thread;
}

namespace Kernel::Arch::x86 {
  /**
   * @brief Where a thread continues when it runs next.
   * @details
   *   A switch is an ordinary function call that returns on another stack. The
   *   compiler already saves what such a call may change, so only the registers
   *   a function must preserve are left to save. They go on the thread's own
   *   stack, and this object holds just the stack pointer.
   *
   *   The kernel uses no floating point or vector registers, so there are none
   *   to save.
   */
  class ThreadContext {
    public:
      /**
       * @brief A function a new thread begins in. It must not return.
       */
      using EntryFunction = void (*)(Thread& thread);

      /**
       * @brief Makes a thread that has not run yet begin in a function.
       * @details The function is entered with interrupts disabled, as every
       *          switch leaves them.
       * @param stackTop One past the highest byte of the thread's stack;
       *                 16-byte aligned.
       * @param entry The function.
       * @param thread The thread, which is passed to `entry`.
       */
      void Initialize(
        VirtualAddress stackTop,
        EntryFunction entry,
        Thread& thread
      );

      /**
       * @brief Saves the running thread here and continues another one.
       * @details Interrupts must be disabled. If the next thread runs a
       *          program, interrupts of the program will use the thread's
       *          stack. Returns when something switches back to this context.
       * @param next The context to continue, saved by an earlier switch or
       *             set up by @ref Initialize.
       */
      void SwitchTo(ThreadContext& next);

    private:
      /**
       * @brief The thread's stack pointer while it is not running. Its
       *        registers are saved on the stack there.
       */
      UIntPtr StackPointer = 0;

      /**
       * @brief One past the highest byte of the thread's stack, or null for
       *        the thread that booted the kernel, which never runs a program.
       */
      VirtualAddress StackTop;
  };
}

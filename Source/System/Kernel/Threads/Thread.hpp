/**
 * @file System/Kernel/Threads/Thread.hpp
 * @brief Declares a kernel thread: a piece of work with its own stack.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <Memory/Types.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/KernelStack.hpp>
#include <Types.hpp>

namespace Kernel {
  class AddressSpace;
  class Process;
  class Scheduler;

  /**
   * @brief One flow of execution in the kernel.
   * @details
   *   Create a thread with the work it does, then pass it to
   *   @ref Scheduler::Start. It runs when the scheduler gives it a processor,
   *   and is finished when its work returns. A thread runs once: it can't be
   *   started again.
   *
   *   Whoever creates a thread owns it, and must keep it until it is finished:
   *   @ref Scheduler::Join waits for that, and @ref IsFinished only asks.
   *   Destroying it then frees the stack.
   */
  class Thread {
    public:
      /**
       * @brief Creates a thread, without starting it.
       * @param name A name for reports, which must outlive the thread.
       * @param body The work the thread does, which must outlive the thread.
       */
      constexpr Thread(const char* name, IRunnable& body)
        : Name(name), Body(&body) {}

      /**
       * @brief Creates a thread that runs in an address space, without
       *        starting it.
       * @param name A name for reports, which must outlive the thread.
       * @param body The work the thread does, which must outlive the thread.
       * @param space The address space that is active while the thread runs. It
       *              must outlive the thread.
       */
      constexpr Thread(const char* name, IRunnable& body, AddressSpace& space)
        : Name(name), Body(&body), Space(&space) {}

      /**
       * @brief Creates a thread that belongs to a process, and runs in its
       *        address space, without starting it.
       * @param name A name for reports, which must outlive the thread.
       * @param body The work the thread does, which must outlive the thread.
       * @param process The process, which must outlive the thread.
       */
      Thread(const char* name, IRunnable& body, Process& process);

      /**
       * @brief Frees the thread's stack.
       * @details Panics if the thread was started and has not finished.
       */
      ~Thread();

      Thread(const Thread&) = delete;
      Thread& operator=(const Thread&) = delete;

      /**
       * @brief Returns the thread that is running on this processor.
       * @return The calling thread, or `nullptr` before the scheduler starts.
       */
      [[nodiscard]] static Thread* GetCurrent();

      /**
       * @brief Tells whether the calling code may wait for something.
       * @return
       *   `true` if it is a thread with interrupts enabled. `false` in an
       *   interrupt handler, while holding a @ref Spinlock, and before the
       *   scheduler starts.
       */
      [[nodiscard]] static bool CanWait();

      /**
       * @brief Returns the thread's name.
       * @return The name it was created with.
       */
      [[nodiscard]] const char* GetName() const {
        return Name;
      }

      /**
       * @brief Returns the scheduler that runs the thread.
       * @details Panics if the thread was not started.
       * @return The scheduler it was started with.
       */
      [[nodiscard]] Scheduler& GetScheduler() const;

      /**
       * @brief Returns the address space the thread was created with.
       * @return The address space, or `nullptr` if the thread only uses the
       *         kernel's.
       */
      [[nodiscard]] AddressSpace* GetAddressSpace() const {
        return Space;
      }

      /**
       * @brief Returns the process the thread belongs to.
       * @return The process, or `nullptr` if it is a thread of the kernel's.
       */
      [[nodiscard]] Process* GetProcess() const {
        return Program;
      }

      /**
       * @brief Tells whether the thread has finished.
       * @return `true` once its work has returned and nothing uses its stack,
       *         so the thread may be destroyed.
       */
      [[nodiscard]] bool IsFinished() const;

      /**
       * @brief Tells whether an address is one the thread reaches by
       *        overflowing its stack.
       * @param address Any address.
       * @return `true` if it is in the unmapped page below the stack.
       */
      [[nodiscard]] bool IsStackOverflow(VirtualAddress address) const;

      /**
       * @brief The next thread on the list this one is on. Only for
       *        @ref LinkedList.
       */
      Thread* Next = nullptr;

      /**
       * @brief The previous thread on the list this one is on. Only for
       *        @ref LinkedList.
       */
      Thread* Previous = nullptr;

    private:
      friend class Scheduler;

      /**
       * @brief The thread's name, for reports.
       */
      const char* Name;

      /**
       * @brief The work the thread does; `nullptr` for the thread that booted
       *        the kernel, which was running already.
       */
      IRunnable* Body = nullptr;

      /**
       * @brief The address space the thread runs in, or `nullptr` if it only
       *        uses the kernel's.
       */
      AddressSpace* Space = nullptr;

      /**
       * @brief The process the thread belongs to, or `nullptr`.
       */
      Process* Program = nullptr;

      /**
       * @brief The scheduler that runs the thread, or `nullptr` if it was not
       *        started.
       */
      Scheduler* Owner = nullptr;

      /**
       * @brief The thread that waits for this one to finish, or `nullptr`.
       *        Guarded by the scheduler's lock.
       */
      Thread* Joiner = nullptr;

      /**
       * @brief The thread's stack; has no memory until the thread is started.
       */
      KernelStack Stack;

      /**
       * @brief Where the thread continues when it runs next.
       */
      Arch::ThreadContext Context;

      /**
       * @brief Whether the thread has finished. Accessed atomically.
       */
      bool Finished = false;

      /**
       * @brief Creates the thread for code that is running already.
       * @param name A name for reports, which must outlive the thread.
       */
      explicit constexpr Thread(const char* name) : Name(name) {}
  };
}

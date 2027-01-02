/**
 * @file System/Kernel/Threads/Thread.hpp
 * @brief Declares a kernel thread: a piece of work with its own stack.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>
#include <LinkedList.hpp>
#include <Memory/Types.hpp>
#include <Threads/IRunnable.hpp>
#include <Threads/KernelStack.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  class AddressSpace;
  class Mutex;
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
       * @param priority How important the thread is.
       */
      constexpr Thread(
        const char* name,
        IRunnable& body,
        ThreadPriority priority = ThreadPriority::Normal
      ) : Name(name),
          OwnPriority(priority),
          Priority(priority),
          Body(&body) {}

      /**
       * @brief Creates a thread that runs in an address space, without
       *        starting it.
       * @param name A name for reports, which must outlive the thread.
       * @param body The work the thread does, which must outlive the thread.
       * @param space The address space that is active while the thread runs. It
       *              must outlive the thread.
       * @param priority How important the thread is.
       */
      constexpr Thread(
        const char* name,
        IRunnable& body,
        AddressSpace& space,
        ThreadPriority priority = ThreadPriority::Normal
      ) : Name(name),
          OwnPriority(priority),
          Priority(priority),
          Body(&body),
          Space(&space) {}

      /**
       * @brief Creates a thread that belongs to a process, and runs in its
       *        address space, without starting it.
       * @param name A name for reports, which must outlive the thread.
       * @param body The work the thread does, which must outlive the thread.
       * @param process The process, which must outlive the thread.
       * @param priority How important the thread is.
       */
      Thread(
        const char* name,
        IRunnable& body,
        Process& process,
        ThreadPriority priority = ThreadPriority::Normal
      );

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
       * @brief Returns how important the thread is now.
       * @return
       *   The priority it was created with, or a higher one while a thread with
       *   that priority waits for a @ref Mutex that this one holds.
       */
      [[nodiscard]] ThreadPriority GetPriority() const {
        return Priority;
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

      /**
       * @brief The thread below this one in the tree that comes before it. Only
       *        for @ref BalancedTree.
       */
      Thread* Left = nullptr;

      /**
       * @brief The thread below this one in the tree that comes after it. Only
       *        for @ref BalancedTree.
       */
      Thread* Right = nullptr;

      /**
       * @brief The thread above this one in the tree. Only for
       *        @ref BalancedTree.
       */
      Thread* Parent = nullptr;

      /**
       * @brief The height of the tree from this thread down. Only for
       *        @ref BalancedTree.
       */
      UInt32 Height = 0;

      /**
       * @brief Tells whether the thread comes before another in the
       *        @ref FairQueue.
       * @param other The other thread.
       * @return `true` if its virtual runtime is lower.
       */
      [[nodiscard]] bool IsBefore(const Thread& other) const {
        return VirtualRuntime < other.VirtualRuntime;
      }

      /**
       * @brief Does nothing, as the thread keeps no summary of those below it.
       *        Only for @ref BalancedTree.
       */
      void Update() {}

    private:
      friend class FairQueue;
      friend class Mutex;
      friend class ReadyQueue;
      friend class Scheduler;

      /**
       * @brief The thread's name, for reports.
       */
      const char* Name;

      /**
       * @brief The priority the thread was created with.
       */
      ThreadPriority OwnPriority = ThreadPriority::Normal;

      /**
       * @brief How important the thread is now; see @ref GetPriority. Guarded
       *        by the scheduler's lock.
       */
      ThreadPriority Priority = ThreadPriority::Normal;

      /**
       * @brief Whether the thread is in the @ref ReadyQueue. Guarded by the
       *        scheduler's lock.
       */
      bool IsReady = false;

      /**
       * @brief The time the thread has used the processor, as its priority
       *        makes it count; see @ref FairQueue. Guarded by the scheduler's
       *        lock.
       */
      UInt64 VirtualRuntime = 0;

      /**
       * @brief How much of its time slice the thread has used, in parts of a
       *        tick; see @ref RunTimer. Guarded by the scheduler's lock.
       */
      UInt32 TimeUsed = 0;

      /**
       * @brief The mutexes the thread holds. Guarded by the lock of all
       *        mutexes.
       */
      LinkedList<Mutex> HeldMutexes;

      /**
       * @brief The mutex the thread waits for, or `nullptr`. Guarded by the
       *        lock of all mutexes.
       */
      Mutex* AwaitedMutex = nullptr;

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

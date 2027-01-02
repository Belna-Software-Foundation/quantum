/**
 * @file System/Kernel/Threads/WaitQueue.hpp
 * @brief Declares the queue of threads that wait for something to happen.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <LinkedList.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Threads that are waiting for something to happen.
   * @details
   *   A thread waits for a condition on some data, such as a buffer that is no
   *   longer empty. The data has a @ref Spinlock, and the queue is created with
   *   that lock. Every function here must be called with it held. A thread then
   *   can't miss a wake-up: nothing can change the data between the moment it
   *   finds the condition false and the moment it is in the queue.
   *
   *   To wait, take the lock, then call @ref Wait in a loop until the condition
   *   holds. Being woken does not prove that it does, since another thread may
   *   have come first:
   *
   *       SpinlockGuard guard(Lock);
   *
   *       while (Count == 0) {
   *         NotEmpty.Wait();
   *       }
   *
   *   To wake, take the lock, change the data, and call @ref WakeOne or
   *   @ref WakeAll. Interrupt handlers may do this too.
   */
  class WaitQueue {
    public:
      /**
       * @brief Creates an empty queue.
       * @param lock The lock that guards what the threads wait for, which must
       *             outlive the queue.
       */
      constexpr explicit WaitQueue(Spinlock& lock) : Lock(lock) {}

      WaitQueue(const WaitQueue&) = delete;
      WaitQueue& operator=(const WaitQueue&) = delete;

      /**
       * @brief Stops the calling thread until it is woken.
       * @details
       *   Releases the lock while the thread waits, so that others can change
       *   the data, and holds it again on return. Panics if the lock is not
       *   held, if the caller holds another spinlock as well or is an interrupt
       *   handler, or if the scheduler has not started.
       */
      void Wait();

      /**
       * @brief Makes the thread that has waited longest ready to run.
       * @details Does nothing if no thread is waiting. Panics if the lock is
       *          not held.
       * @return The thread, which can't go on before the lock is released, or
       *         `nullptr` if none was waiting.
       */
      Thread* WakeOne();

      /**
       * @brief Makes every waiting thread ready to run, in the order they came.
       * @details Panics if the lock is not held.
       */
      void WakeAll();

      /**
       * @brief Tells whether no thread is waiting.
       * @return `true` if the queue is empty.
       */
      [[nodiscard]] bool IsEmpty() const {
        return Waiting.IsEmpty();
      }

      /**
       * @brief Returns the highest priority of the waiting threads.
       * @details Panics if the lock is not held.
       * @return The priority, or the lowest there is if no thread is waiting.
       */
      [[nodiscard]] ThreadPriority GetHighestPriority() const;

    private:
      /**
       * @brief The lock that guards the queue and what its threads wait for.
       */
      Spinlock& Lock;

      /**
       * @brief The waiting threads, the one that has waited longest first.
       */
      LinkedList<Thread> Waiting;

      /**
       * @brief Panics unless @ref Lock is held.
       */
      void RequireLocked() const;
  };
}

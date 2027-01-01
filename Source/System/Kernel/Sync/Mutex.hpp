/**
 * @file System/Kernel/Sync/Mutex.hpp
 * @brief Declares the lock that threads wait for without using the processor.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Sync/Spinlock.hpp>
#include <Threads/Thread.hpp>
#include <Threads/WaitQueue.hpp>

namespace Kernel {
  /**
   * @brief A lock that one thread at a time holds, while others sleep until it
   *        is their turn.
   * @details
   *   For data that only threads use, when the work on it is long or may itself
   *   wait: the holder can be interrupted, lose the processor, sleep, and take
   *   other locks. A @ref Spinlock is for work of a few instructions, and for
   *   data that interrupt handlers use too.
   *
   *   The thread that locks a mutex must also unlock it, before it finishes. A
   *   @ref MutexGuard does so at the end of a scope. The mutex goes to waiting
   *   threads in the order they came, so none of them waits forever.
   *
   *   Must not be destroyed while a thread holds it or waits for it.
   */
  class Mutex {
    public:
      constexpr Mutex() = default;

      Mutex(const Mutex&) = delete;
      Mutex& operator=(const Mutex&) = delete;

      /**
       * @brief Takes the mutex, waiting until it is free.
       * @details
       *   Panics if the calling thread holds it already, if interrupts are
       *   disabled, since the caller then holds a @ref Spinlock or is an
       *   interrupt handler, or if the scheduler has not started.
       */
      void Lock();

      /**
       * @brief Takes the mutex if it is free.
       * @details Never waits, but panics as @ref Lock does if interrupts are
       *          disabled or the scheduler has not started.
       * @return `true` if the calling thread now holds the mutex, `false` if a
       *         thread, which may be the calling one, held it already.
       */
      [[nodiscard]] bool TryLock();

      /**
       * @brief Gives the mutex to the thread that has waited longest, or frees
       *        it if none is waiting.
       * @details Panics if the calling thread does not hold the mutex.
       */
      void Unlock();

    private:
      /**
       * @brief Guards the other members.
       */
      Spinlock StateLock;

      /**
       * @brief The thread that holds the mutex, or `nullptr` if it is free.
       */
      Thread* Owner = nullptr;

      /**
       * @brief The threads that wait for the mutex.
       */
      WaitQueue Waiting {StateLock};

      /**
       * @brief Returns the calling thread.
       * @details Panics if it may not wait now.
       * @return The thread.
       */
      [[nodiscard]] static Thread& RequireThread();
  };
}

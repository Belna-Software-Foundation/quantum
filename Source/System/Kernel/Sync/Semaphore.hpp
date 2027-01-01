/**
 * @file System/Kernel/Sync/Semaphore.hpp
 * @brief Declares the counter that threads wait on while it is 0.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Sync/Spinlock.hpp>
#include <Threads/WaitQueue.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A number of permits, which threads take and give back.
   * @details
   *   Has two main uses. With a number of permits to start with, it limits how
   *   many threads do something at once: each takes a permit first and gives it
   *   back afterwards. With none, it announces events: whoever causes one adds
   *   a permit, and a thread that waits for one takes it. Events are counted,
   *   so none is missed if no thread is waiting yet.
   *
   *   Unlike a @ref Mutex, it belongs to no thread. Any code may add permits,
   *   interrupt handlers included. Permits go to waiting threads in the order
   *   they came.
   *
   *   Must not be destroyed while a thread waits for it.
   */
  class Semaphore {
    public:
      /**
       * @brief Creates the semaphore.
       * @param count The number of permits to start with.
       */
      constexpr explicit Semaphore(UInt32 count) : Count(count) {}

      Semaphore(const Semaphore&) = delete;
      Semaphore& operator=(const Semaphore&) = delete;

      /**
       * @brief Takes a permit, waiting until there is one.
       * @details
       *   Panics if interrupts are disabled, since the caller then holds a
       *   @ref Spinlock or is an interrupt handler, or if the scheduler has not
       *   started.
       */
      void Acquire();

      /**
       * @brief Takes a permit if there is one.
       * @details Never waits, so interrupt handlers may call this.
       * @return `true` if it took one.
       */
      [[nodiscard]] bool TryAcquire();

      /**
       * @brief Adds a permit, or gives it to the thread that has waited
       *        longest.
       * @details Interrupt handlers may call this. Panics if the number of
       *          permits no longer fits in 32 bits.
       */
      void Release();

    private:
      /**
       * @brief Guards the other members.
       */
      Spinlock StateLock;

      /**
       * @brief The permits nobody has taken. 0 while threads are waiting.
       */
      UInt32 Count;

      /**
       * @brief The threads that wait for a permit.
       */
      WaitQueue Waiting {StateLock};
  };
}

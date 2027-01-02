/**
 * @file System/Kernel/Sync/Spinlock.hpp
 * @brief Declares the spinlock that disables interrupts while held.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A busy-waiting lock that also disables interrupts while held, so
   *        it can be taken from interrupt handlers.
   * @details Not recursive: taking a lock the processor already holds
   *          deadlocks.
   */
  class Spinlock {
    public:
      /**
       * @brief Disables interrupts, then spins until the lock is acquired.
       * @details Saves whether interrupts were enabled, for @ref Unlock to
       *          restore.
       */
      void Lock();

      /**
       * @brief Releases the lock, then re-enables interrupts if they were
       *        enabled when @ref Lock was called.
       * @details If a thread that was woken meanwhile is more urgent than the
       *          calling one, it runs first.
       */
      void Unlock();

      /**
       * @brief Releases the lock but leaves interrupts disabled.
       * @details For the scheduler, which must not be interrupted between
       *          releasing a waiting thread's lock and leaving the thread.
       * @return Whether @ref Unlock would have enabled interrupts. The caller
       *         must pass it to the arch code that restores them.
       */
      [[nodiscard]] bool UnlockKeepingInterruptsDisabled();

      /**
       * @brief Tells whether anything holds the lock, for checks.
       * @return `true` if the lock is held, by the caller or not.
       */
      [[nodiscard]] bool IsLocked() const;

    private:
      /**
       * @brief `1` while the lock is held, `0` when free. Accessed atomically.
       */
      UInt32 Locked = 0;

      /**
       * @brief Whether interrupts were enabled before the holder's @ref Lock.
       * @details Written only by the holder, after acquiring the lock.
       */
      bool InterruptsWereEnabled = false;
  };
}

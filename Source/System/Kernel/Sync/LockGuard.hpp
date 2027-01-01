/**
 * @file System/Kernel/Sync/LockGuard.hpp
 * @brief Implements the scoped holder of any kind of lock.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Holds a lock for the guard's lifetime.
   * @details Code uses the names for each kind of lock, @ref SpinlockGuard and
   *          @ref MutexGuard.
   * @tparam LockType The type of the lock, which has `Lock()` and `Unlock()`.
   */
  template<typename LockType>
  class LockGuard {
    public:
      /**
       * @brief Takes the lock.
       * @param lock The lock to hold until the guard is destroyed.
       */
      explicit LockGuard(LockType& lock) : Held(lock) {
        lock.Lock();
      }

      /**
       * @brief Releases the lock.
       */
      ~LockGuard() {
        Held.Unlock();
      }

      LockGuard(const LockGuard&) = delete;
      LockGuard& operator=(const LockGuard&) = delete;

    private:
      /**
       * @brief The held lock.
       */
      LockType& Held;
  };
}

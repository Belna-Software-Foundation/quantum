/**
 * @file System/Kernel/Sync/SpinlockGuard.hpp
 * @brief Implements the scoped holder of a @ref Kernel::Spinlock.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Sync/Spinlock.hpp>

namespace Kernel {
  /**
   * @brief Holds a @ref Spinlock for the guard's lifetime.
   */
  class SpinlockGuard {
    public:
      /**
       * @brief Takes the lock.
       * @param lock The lock to hold until the guard is destroyed.
       */
      explicit SpinlockGuard(Spinlock& lock) : Lock(lock) {
        lock.Lock();
      }

      /**
       * @brief Releases the lock.
       */
      ~SpinlockGuard() {
        Lock.Unlock();
      }

      SpinlockGuard(const SpinlockGuard&) = delete;
      SpinlockGuard& operator=(const SpinlockGuard&) = delete;

    private:
      /**
       * @brief The held lock.
       */
      Spinlock& Lock;
  };
}

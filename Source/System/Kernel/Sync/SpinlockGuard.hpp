/**
 * @file System/Kernel/Sync/SpinlockGuard.hpp
 * @brief Defines the scoped holder of a @ref Kernel::Spinlock.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Sync/LockGuard.hpp>
#include <Sync/Spinlock.hpp>

namespace Kernel {
  /**
   * @brief Holds a @ref Spinlock for the guard's lifetime.
   */
  using SpinlockGuard = LockGuard<Spinlock>;
}

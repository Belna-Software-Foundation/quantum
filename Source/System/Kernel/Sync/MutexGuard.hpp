/**
 * @file System/Kernel/Sync/MutexGuard.hpp
 * @brief Defines the scoped holder of a @ref Kernel::Mutex.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Sync/LockGuard.hpp>
#include <Sync/Mutex.hpp>

namespace Kernel {
  /**
   * @brief Holds a @ref Mutex for the guard's lifetime.
   */
  using MutexGuard = LockGuard<Mutex>;
}

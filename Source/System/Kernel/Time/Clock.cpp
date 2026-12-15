/**
 * @file System/Kernel/Time/Clock.cpp
 * @brief Implements the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Time/Clock.hpp>

namespace Kernel {
  void Clock::Tick() {
    __atomic_add_fetch(&Ticks, 1, __ATOMIC_RELAXED);
  }

  UInt64 Clock::GetTicks() const {
    return __atomic_load_n(&Ticks, __ATOMIC_RELAXED);
  }

  UInt64 Clock::GetMilliseconds() const {
    return GetTicks() * (1000 / TickFrequency);
  }
}

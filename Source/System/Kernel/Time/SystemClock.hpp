/**
 * @file System/Kernel/Time/SystemClock.hpp
 * @brief Declares the kernel's clock, driven by the timer interrupt.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Time/Clock.hpp>

namespace Kernel {
  /**
   * @brief Starts the timer and counts its ticks in the system clock.
   * @details Call once, after @ref InitializeInterrupts. Ticks arrive once
   *          interrupts are enabled.
   */
  void InitializeSystemClock();

  /**
   * @brief Returns the system clock.
   * @return The clock @ref InitializeSystemClock started.
   */
  [[nodiscard]] const Clock& GetSystemClock();

  /**
   * @brief Waits at least a number of milliseconds, halting between ticks.
   * @details Panics if interrupts are disabled, since no tick would come.
   * @param milliseconds How long to wait.
   */
  void Sleep(UInt64 milliseconds);
}

/**
 * @file System/Kernel/Arch/x86/Timer.hpp
 * @brief Declares the periodic timer: channel 0 of the 8254 PIT.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The interrupt line the timer raises.
   */
  inline constexpr UInt32 TimerInterruptLine = 0;

  /**
   * @brief Starts the timer interrupting periodically.
   * @details
   *   The PIT divides its 1.193182 MHz clock by a whole number, so the rate is
   *   the nearest it can make: 1000 Hz comes out as about 1000.15 Hz. Panics if
   *   `frequency` is below 19 Hz or above the PIT's clock. Handle
   *   @ref TimerInterruptLine before calling it.
   * @param frequency The interrupts per second wanted.
   */
  void StartTimer(UInt32 frequency);
}

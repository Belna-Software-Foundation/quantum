/**
 * @file System/Kernel/Arch/x86/Time/Timer.hpp
 * @brief Declares the periodic timer: channel 0 of the 8254 PIT.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The periodic timer: channel 0 of the 8254 PIT, which raises an
   *        interrupt line at a steady rate once started.
   */
  class Timer {
    public:
      /**
       * @brief The interrupt line the timer raises.
       */
      static constexpr UInt32 InterruptLine = 0;

      /**
       * @brief Starts the timer interrupting periodically.
       * @details
       *   The PIT divides its 1.193182 MHz clock by a whole number, so the
       *   rate is the nearest it can make: 1000 Hz comes out as about
       *   1000.15 Hz. Panics if `frequency` is below 19 Hz or above the PIT's
       *   clock. Set a handler for @ref InterruptLine before calling it.
       * @param frequency The interrupts per second wanted.
       */
      void Start(UInt32 frequency);

      /**
       * @brief Returns the rate the timer was started at.
       * @return The interrupts per second asked for in @ref Start, or 0 if
       *         the timer has not been started.
       */
      [[nodiscard]] UInt32 GetFrequency() const {
        return Frequency;
      }

    private:
      /**
       * @brief The interrupts per second asked for, or 0 before @ref Start.
       */
      UInt32 Frequency = 0;
  };

  /**
   * @brief The machine's periodic timer.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern Timer KernelTimer;
}

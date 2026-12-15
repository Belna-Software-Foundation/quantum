/**
 * @file System/Kernel/Time/Clock.hpp
 * @brief Declares the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Counts timer ticks since the timer started.
   * @details The count is 64 bits, so it does not wrap in any uptime that
   *          matters, and is read and updated atomically, so a tick from an
   *          interrupt never tears a read.
   */
  class Clock {
    public:
      /**
       * @brief The ticks per second the timer is started at.
       */
      static constexpr UInt32 TickFrequency = 1000;

      static_assert(
        1000 % TickFrequency == 0,
        "GetMilliseconds() needs a whole number of milliseconds per tick"
      );

      /**
       * @brief Counts one tick; called from the timer interrupt.
       */
      void Tick();

      /**
       * @brief Returns the ticks counted so far.
       * @return The count.
       */
      [[nodiscard]] UInt64 GetTicks() const;

      /**
       * @brief Returns the time since the timer started.
       * @return The time, in milliseconds.
       */
      [[nodiscard]] UInt64 GetMilliseconds() const;

    private:
      /**
       * @brief The ticks counted so far.
       * @details 8-byte aligned, so 32-bit x86 can update it atomically.
       */
      alignas(8) UInt64 Ticks = 0;
  };
}

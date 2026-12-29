/**
 * @file System/Kernel/Time/Clock.hpp
 * @brief Declares the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Interrupts/IInterruptHandler.hpp>

namespace Kernel {
  /**
   * @brief Counts timer ticks since the timer started.
   * @details
   *   The clock handles the timer's interrupt itself: each one is a tick. The
   *   count is 64 bits, so it does not wrap in any uptime that matters, and is
   *   read and updated atomically, so a tick from an interrupt never tears a
   *   read.
   */
  class Clock final : public IInterruptHandler {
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
       * @brief Starts the arch timer at @ref TickFrequency, with this clock
       *        counting its ticks.
       * @details
       *   Call once, after the interrupt controller is set up. Ticks arrive
       *   once interrupts are enabled. Panics if the timer's interrupt line
       *   already has a handler.
       */
      void Start();

      /**
       * @brief Handles the timer's interrupt by counting a tick.
       */
      void HandleInterrupt() override;

      /**
       * @brief Counts one tick.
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

      /**
       * @brief Waits at least a number of milliseconds, halting the processor
       *        between ticks.
       * @details Panics if interrupts are disabled, since no tick would come.
       * @param milliseconds How long to wait.
       */
      void Sleep(UInt64 milliseconds) const;

    private:
      /**
       * @brief The ticks counted so far.
       * @details 8-byte aligned, so 32-bit x86 can update it atomically.
       */
      alignas(8) UInt64 Ticks = 0;
  };

  /**
   * @brief The kernel's clock, driven by the arch timer once started.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern Clock KernelClock;
}

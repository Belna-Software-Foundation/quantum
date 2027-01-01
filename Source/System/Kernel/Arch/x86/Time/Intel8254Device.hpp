/**
 * @file System/Kernel/Arch/x86/Time/Intel8254Device.hpp
 * @brief Declares the periodic timer: channel 0 of the 8254 PIT.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Interrupts/IInterruptHandler.hpp>
#include <Result.hpp>
#include <Time/TimerDevice.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The periodic timer: channel 0 of the 8254 PIT, which raises an
   *        interrupt line at a steady rate once started.
   * @details The PIT divides its 1.193182 MHz clock by a whole number, so the
   *          rate is the nearest it can make: 1000 Hz comes out as about
   *          1000.15 Hz. It can't do less than 19 Hz.
   */
  class Intel8254Device final : public TimerDevice, public IInterruptHandler {
    public:
      /**
       * @brief Creates the object, without touching the hardware.
       */
      constexpr Intel8254Device() : TimerDevice("8254 timer") {}

      /**
       * @brief Handles the timer's interrupt, which is one tick.
       */
      void HandleInterrupt() override;

    private:
      /**
       * @brief The interrupt line the timer raises.
       */
      static constexpr UInt32 InterruptLine = 0;

      /**
       * @brief Starts the timer interrupting periodically.
       * @return Success, or @ref Error::InvalidArgument if the PIT can't make
       *         the rate that was set.
       */
      [[nodiscard]] Result<void> Initialize() override;
  };
}

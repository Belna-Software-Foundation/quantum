/**
 * @file System/Kernel/Testing/Host/Fakes/FakeTimer.hpp
 * @brief Implements a timer that ticks when a test says so.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Result.hpp>
#include <Time/TimerDevice.hpp>

namespace Kernel::Testing {
  /**
   * @brief A timer without hardware.
   */
  class FakeTimer final : public TimerDevice {
    public:
      /**
       * @brief Creates the timer.
       */
      FakeTimer() : TimerDevice("Fake timer") {}

      /**
       * @brief Whether the timer starts.
       */
      bool IsPresent = true;

      /**
       * @brief Ticks once.
       */
      void Tick() {
        ReportTick();
      }

    private:
      [[nodiscard]] Result<void> Initialize() override {
        return IsPresent
          ? Result<void>::Success()
          : Result<void>::Failure(Error::NotFound);
      }
  };
}

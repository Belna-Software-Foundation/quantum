/**
 * @file System/Kernel/Testing/Host/Fakes/FakeKeyboardDevice.hpp
 * @brief Implements a device whose keys the tests press.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/Key.hpp>
#include <Input/KeyboardDevice.hpp>
#include <Result.hpp>

namespace Kernel::Testing {
  /**
   * @brief A device with keys, but without hardware.
   */
  class FakeKeyboardDevice final : public KeyboardDevice {
    public:
      /**
       * @brief Creates the device.
       */
      FakeKeyboardDevice() : KeyboardDevice("Fake keyboard") {}

      /**
       * @brief Whether the device starts.
       */
      bool IsPresent = true;

      /**
       * @brief Presses a key, or holds it if it is down already.
       * @param key The key.
       */
      void Press(Key key) {
        ReportKey(
          {
            .Code = key,
            .IsPressed = true
          }
        );
      }

      /**
       * @brief Releases a key.
       * @param key The key.
       */
      void Release(Key key) {
        ReportKey(
          {
            .Code = key,
            .IsPressed = false
          }
        );
      }

    private:
      [[nodiscard]] Result<void> Initialize() override {
        return IsPresent
          ? Result<void>::Success()
          : Result<void>::Failure(Error::NotFound);
      }
  };
}

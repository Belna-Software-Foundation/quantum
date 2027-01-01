/**
 * @file System/Kernel/Testing/Host/Fakes/FakeKeyboardController.hpp
 * @brief Declares the test controls for the host fake of the keyboard
 *        controller.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief Makes a byte the next one the fake keyboard controller returns, as
   *        if the keyboard had sent it. Does not raise the interrupt line.
   * @param scanCode The byte.
   */
  void SendFakeScanCode(UInt8 scanCode);

  /**
   * @brief Sets whether the fake machine has a keyboard controller.
   * @param present `false` to make its initialization fail.
   */
  void SetFakeKeyboardControllerPresent(bool present);
}

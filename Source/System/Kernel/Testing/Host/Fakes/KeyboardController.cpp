/**
 * @file System/Kernel/Testing/Host/Fakes/KeyboardController.cpp
 * @brief Implements the host fake of the x86 keyboard controller.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <deque>

#include <Arch/x86/Input/KeyboardController.hpp>
#include <Testing/Host/Fakes/FakeKeyboardController.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The bytes the keyboard sent that were not read yet.
     */
    std::deque<UInt8> ScanCodes;

    /**
     * @brief Whether there is a controller.
     */
    bool IsPresent = true;
  }

  KeyboardController KernelKeyboardController;

  Result<void> KeyboardController::Initialize() {
    ScanCodes.clear();

    return IsPresent
      ? Result<void>::Success()
      : Result<void>::Failure(Error::NotFound);
  }

  Result<UInt8> KeyboardController::ReadScanCode() {
    if (ScanCodes.empty()) {
      return Result<UInt8>::Failure(Error::NotFound);
    } else {
      UInt8 scanCode = ScanCodes.front();

      ScanCodes.pop_front();

      return Result<UInt8>::Success(scanCode);
    }
  }
}

namespace Kernel::Testing {
  void SendFakeScanCode(UInt8 scanCode) {
    Arch::x86::ScanCodes.push_back(scanCode);
  }

  void SetFakeKeyboardControllerPresent(bool present) {
    Arch::x86::IsPresent = present;
  }
}

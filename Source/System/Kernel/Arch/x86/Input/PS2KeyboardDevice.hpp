/**
 * @file System/Kernel/Arch/x86/Input/PS2KeyboardDevice.hpp
 * @brief Declares the keyboard controller: the PS/2 controller (an 8042).
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/KeyboardDevice.hpp>
#include <Input/ScanCodeDecoder.hpp>
#include <Interrupts/IInterruptHandler.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief The keyboard controller: the PS/2 controller (an 8042), which raises
   *        an interrupt line for each byte the keyboard sends.
   * @details
   *   The bytes are scan codes of set 1, whatever the keyboard itself uses: the
   *   controller translates them. A mouse on the controller is turned off.
   */
  class PS2KeyboardDevice final
    : public KeyboardDevice, public IInterruptHandler {
    public:
      /**
       * @brief Creates the object, without touching the hardware.
       */
      constexpr PS2KeyboardDevice()
        : KeyboardDevice("PS/2 keyboard controller") {}

      /**
       * @brief Handles the keyboard's interrupt: reads a byte, and reports the
       *        key that it completes, if any.
       */
      void HandleInterrupt() override;

    private:
      /**
       * @brief The interrupt line the controller raises for the keyboard.
       */
      static constexpr UInt32 InterruptLine = 1;

      /**
       * @brief Turns the bytes into keys. Only for @ref HandleInterrupt.
       */
      ScanCodeDecoder Decoder;

      /**
       * @brief Turns on the keyboard and its interrupt.
       * @details Drops what was typed before.
       * @return Success, or @ref Error::NotFound if no controller answers.
       */
      [[nodiscard]] Result<void> Initialize() override;

      /**
       * @brief Reads the byte the keyboard sent.
       * @details Until it is read, the controller takes no other.
       * @return The byte, or @ref Error::NotFound if there is none.
       */
      [[nodiscard]] Result<UInt8> ReadScanCode();
  };
}

/**
 * @file System/Kernel/Arch/x86/Input/KeyboardController.hpp
 * @brief Declares the keyboard controller: the PS/2 controller (an 8042).
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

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
  class KeyboardController {
    public:
      /**
       * @brief The interrupt line the controller raises for the keyboard.
       */
      static constexpr UInt32 InterruptLine = 1;

      /**
       * @brief Turns on the keyboard and its interrupt.
       * @details
       *   Drops what was typed before. Call once, before setting a handler for
       *   @ref InterruptLine, since its answers to commands could otherwise be
       *   taken for keys.
       * @return Success, or @ref Error::NotFound if no controller answers.
       */
      [[nodiscard]] Result<void> Initialize();

      /**
       * @brief Reads the byte the keyboard sent.
       * @details Until it is read, the controller takes no other.
       * @return The byte, or @ref Error::NotFound if there is none.
       */
      [[nodiscard]] Result<UInt8> ReadScanCode();
  };

  /**
   * @brief The machine's keyboard controller.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern KeyboardController KernelKeyboardController;
}

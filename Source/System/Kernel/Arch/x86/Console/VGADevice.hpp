/**
 * @file System/Kernel/Arch/x86/Console/VGADevice.hpp
 * @brief Declares the screen: a VGA display in text mode.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/Console/TextScreen.hpp>
#include <Console/OutputDevice.hpp>
#include <Result.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief A VGA display in text mode, with 25 rows of 80 characters.
   * @details The BIOS sets that mode, and the bootloader keeps it, since the
   *          kernel's Multiboot2 header asks for no other.
   */
  class VGADevice final : public OutputDevice {
    public:
      /**
       * @brief Creates the object, without touching the hardware.
       */
      constexpr VGADevice() : OutputDevice("VGA display") {}

      /**
       * @brief Shows one character, and moves the cursor behind it.
       * @details See @ref TextScreen::Put for the control characters.
       * @param character The character to show.
       */
      void Put(char character) override;

    private:
      /**
       * @brief The text on the screen.
       */
      TextScreen Screen;

      /**
       * @brief Clears the screen.
       * @details
       *   Reaches the display's memory through the direct map. That part of it
       *   exists from the kernel's first instruction on, before
       *   @ref PhysicalMemory::InitializeDirectMap makes the rest, so the
       *   display can start before anything else.
       * @return Success. It can't tell whether there is a display.
       */
      [[nodiscard]] Result<void> Initialize() override;

      /**
       * @brief Moves the cursor the user sees to where the text continues.
       */
      void ShowCursor() const;
  };
}

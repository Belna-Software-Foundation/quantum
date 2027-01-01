/**
 * @file System/Kernel/Arch/x86/Console/VGADisplay.hpp
 * @brief Declares the screen: a VGA display in text mode.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch/x86/Console/TextScreen.hpp>
#include <Console/IOutputSink.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief A VGA display in text mode, with 25 rows of 80 characters.
   * @details The BIOS sets that mode, and the bootloader keeps it, since the
   *          kernel's Multiboot2 header asks for no other.
   */
  class VGADisplay final : public IOutputSink {
    public:
      /**
       * @brief Clears the screen; call before the first @ref Put.
       * @details Needs the direct map, through which the display's memory is
       *          reached.
       */
      void Initialize();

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
       * @brief Moves the cursor the user sees to where the text continues.
       */
      void ShowCursor() const;
  };

  /**
   * @brief The machine's display.
   * @details Constant initialized: no constructor runs for globals. Pass it to
   *          @ref AddOutputSink to have the console write to it.
   */
  extern VGADisplay KernelDisplay;
}

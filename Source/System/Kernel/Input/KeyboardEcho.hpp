/**
 * @file System/Kernel/Input/KeyboardEcho.hpp
 * @brief Declares the work of showing on the console what is typed.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/KeyboardInput.hpp>
#include <Input/KeyEvent.hpp>
#include <Threads/IRunnable.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Shows on the console what is typed, for a thread of its own.
   * @details
   *   Characters appear as they are, and Backspace erases them again, back to
   *   the start of the line. A key that types nothing appears by name, such as
   *   `[Page Up]`, with Control and Alt if they are held: `[Control+C]`. Keys
   *   that only change what others do don't appear by themselves.
   */
  class KeyboardEcho final : public IRunnable {
    public:
      /**
       * @brief Creates the work.
       * @param source The input to show, which nothing else should read. It
       *               must outlive this object.
       */
      constexpr explicit KeyboardEcho(KeyboardInput& source)
        : Source(source) {}

      /**
       * @brief Shows keys as they are pressed, forever.
       */
      void Run() override;

      /**
       * @brief Shows one key.
       * @param event What happened to the key. A release shows nothing.
       */
      void Show(const KeyEvent& event);

    private:
      /**
       * @brief The input to show.
       */
      KeyboardInput& Source;

      /**
       * @brief The number of characters shown since the start of the line.
       */
      Size LineLength = 0;

      /**
       * @brief Shows the character a key typed.
       * @param character The character.
       */
      void ShowCharacter(char character);

      /**
       * @brief Shows the name of a key that typed nothing.
       * @param event What happened to the key.
       */
      void ShowName(const KeyEvent& event);
  };
}

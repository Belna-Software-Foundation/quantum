/**
 * @file System/Kernel/Input/KeyEvent.hpp
 * @brief Defines what a keyboard reports when a key moves.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/Key.hpp>
#include <Input/KeyModifiers.hpp>

namespace Kernel {
  /**
   * @brief A key that was pressed or released.
   */
  struct KeyEvent {
      /**
       * @brief The key.
       */
      Key Code = Key::None;

      /**
       * @brief Whether the key was pressed, rather than released.
       */
      bool IsPressed = false;

      /**
       * @brief Whether the key was down already: a key that is held is reported
       *        as pressed again and again.
       */
      bool IsRepeat = false;

      /**
       * @brief The character the press types, or `\0` if it types none.
       * @details The Enter key types `\n`, and Backspace `\b`. Always `\0`
       *          for a release, and while Control or Alt is held.
       */
      char Character = '\0';

      /**
       * @brief The modifiers in effect, this key included.
       */
      KeyModifiers Modifiers;
  };
}

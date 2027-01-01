/**
 * @file System/Kernel/Input/KeyEvent.hpp
 * @brief Defines what a thread reads when a key moves.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/KeyModifiers.hpp>
#include <Input/KeyMovement.hpp>

namespace Kernel {
  /**
   * @brief A key that was pressed or released, and what that means.
   */
  struct KeyEvent : KeyMovement {
      /**
       * @brief Whether the key was pressed while it was down already, because
       *        it is held.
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
      KeyModifiers Modifiers {};
  };
}

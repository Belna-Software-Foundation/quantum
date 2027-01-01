/**
 * @file System/Kernel/Input/KeyMovement.hpp
 * @brief Defines what a keyboard device reports when a key moves.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/Key.hpp>

namespace Kernel {
  /**
   * @brief A key that went down or came up, which is all that a keyboard
   *        device knows.
   */
  struct KeyMovement {
      /**
       * @brief The key.
       */
      Key Code = Key::None;

      /**
       * @brief Whether the key was pressed, rather than released.
       * @details A key that is held is pressed again and again.
       */
      bool IsPressed = false;
  };
}

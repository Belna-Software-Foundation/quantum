/**
 * @file System/Kernel/Input/KeyModifiers.hpp
 * @brief Defines the state of the keys that change what other keys do.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Which of the keys that change what other keys do are in effect.
   */
  struct KeyModifiers {
      /**
       * @brief Whether a Shift key is held.
       */
      bool Shift = false;

      /**
       * @brief Whether a Control key is held.
       */
      bool Control = false;

      /**
       * @brief Whether an Alt key is held.
       */
      bool Alt = false;

      /**
       * @brief Whether Caps Lock is on, which swaps small and capital letters.
       */
      bool CapsLock = false;

      /**
       * @brief Whether Num Lock is on, which makes the number block type
       *        digits.
       */
      bool NumLock = false;
  };
}

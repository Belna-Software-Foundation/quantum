/**
 * @file System/Kernel/Input/KeyboardLayout.hpp
 * @brief Declares which character each key types on the keyboards of a
 *        country.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Input/Key.hpp>
#include <Input/KeyModifiers.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Which character each key types.
   * @details An object is one layout, made from two strings; the class is the
   *          same for all of them.
   */
  class KeyboardLayout {
    public:
      /**
       * @brief The number of keys that type a character: @ref Key::A to
       *        @ref Key::KeypadEnter.
       */
      static constexpr Size CharacterKeyCount =
        static_cast<Size>(Key::KeypadEnter) - static_cast<Size>(Key::A) + 1;

      /**
       * @brief Creates a layout.
       * @details Both strings have a character for each key from @ref Key::A to
       *          @ref Key::KeypadEnter, in order, and must outlive the layout.
       * @param plain What the keys type by themselves.
       * @param shifted What they type with Shift.
       */
      constexpr KeyboardLayout(
        const char (&plain)[CharacterKeyCount + 1],
        const char (&shifted)[CharacterKeyCount + 1]
      ) : Plain(plain), Shifted(shifted) {}

      /**
       * @brief Returns the character a key types.
       * @param key The key.
       * @param modifiers The modifiers in effect.
       * @return The character, or `\0` if the key types none.
       */
      [[nodiscard]] char GetCharacter(
        Key key,
        const KeyModifiers& modifiers
      ) const;

    private:
      /**
       * @brief What the keys type by themselves.
       */
      const char* Plain;

      /**
       * @brief What the keys type with Shift.
       */
      const char* Shifted;
  };

  /**
   * @brief The layout of US keyboards.
   */
  extern const KeyboardLayout USKeyboardLayout;
}

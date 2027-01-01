/**
 * @file System/Kernel/Input/KeyboardLayout.cpp
 * @brief Implements which character each key types on the keyboards of a
 *        country.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Input/KeyboardLayout.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Tells whether a key is in a range of keys.
     * @param key The key.
     * @param first The first key of the range.
     * @param last The last key of the range.
     * @return `true` if it is one of them.
     */
    constexpr bool IsBetween(Key key, Key first, Key last) {
      return first <= key && key <= last;
    }
  }

  constexpr KeyboardLayout USKeyboardLayout(
    "abcdefghijklmnopqrstuvwxyz"
    "0123456789"
    "-=[]\\;'`,./ \n\t\b"
    "0123456789.+-*/\n",
    "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
    ")!@#$%^&*("
    "_+{}|:\"~<>? \n\t\b"
    "0123456789.+-*/\n"
  );

  char KeyboardLayout::GetCharacter(
    Key key,
    const KeyModifiers& modifiers
  ) const {
    bool needsNumLock = IsBetween(key, Key::Keypad0, Key::KeypadPeriod);

    if (
      !IsBetween(key, Key::A, Key::KeypadEnter) ||
      modifiers.Control ||
      modifiers.Alt ||
      (needsNumLock && !modifiers.NumLock)
    ) {
      return '\0';
    } else {
      bool swapsCase = modifiers.CapsLock && IsBetween(key, Key::A, Key::Z);
      const char* characters = modifiers.Shift != swapsCase ? Shifted : Plain;

      return characters[static_cast<Size>(key) - static_cast<Size>(Key::A)];
    }
  }
}

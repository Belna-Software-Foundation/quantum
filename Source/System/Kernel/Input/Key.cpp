/**
 * @file System/Kernel/Input/Key.cpp
 * @brief Implements the names of the keys of a keyboard.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Input/Key.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The name of each @ref Key, in order.
     */
    constexpr const char* KeyNames[] = {
      "None", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
      "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "0", "1",
      "2", "3", "4", "5", "6", "7", "8", "9", "Minus", "Equals", "Left Bracket",
      "Right Bracket", "Backslash", "Semicolon", "Apostrophe", "Grave", "Comma",
      "Period", "Slash", "Space", "Enter", "Tab", "Backspace", "Keypad 0",
      "Keypad 1", "Keypad 2", "Keypad 3", "Keypad 4", "Keypad 5", "Keypad 6",
      "Keypad 7", "Keypad 8", "Keypad 9", "Keypad Period", "Keypad Plus",
      "Keypad Minus", "Keypad Multiply", "Keypad Divide", "Keypad Enter",
      "Left Shift", "Right Shift", "Left Control", "Right Control", "Left Alt",
      "Right Alt", "Left Super", "Right Super", "Caps Lock", "Num Lock",
      "Scroll Lock", "Escape", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8",
      "F9", "F10", "F11", "F12", "Insert", "Delete", "Home", "End", "Page Up",
      "Page Down", "Up", "Down", "Left", "Right", "Print Screen", "Pause",
      "Menu"
    };

    static_assert(
      sizeof(KeyNames) / sizeof(KeyNames[0]) == KeyCount,
      "every key needs a name"
    );
  }

  const char* GetKeyName(Key key) {
    return KeyNames[static_cast<Size>(key)];
  }
}

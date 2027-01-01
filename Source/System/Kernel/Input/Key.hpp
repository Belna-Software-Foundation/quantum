/**
 * @file System/Kernel/Input/Key.hpp
 * @brief Declares the keys of a keyboard and their names.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A key of a keyboard.
   * @details
   *   A key is named for what it types on a US keyboard, whatever it types with
   *   the @ref KeyboardLayout in use, and keeps its name while Shift is held.
   *   The order matters: a layout has a character for each key from `A` to
   *   `KeypadEnter`.
   */
  enum class Key : UInt8 {
    // No key.
    None,

    // The main block's keys that type a character.
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y,
    Z, Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8,
    Digit9, Minus, Equals, LeftBracket, RightBracket, Backslash, Semicolon,
    Apostrophe, Grave, Comma, Period, Slash, Space, Enter, Tab, Backspace,

    // The number block on the right.
    Keypad0, Keypad1, Keypad2, Keypad3, Keypad4, Keypad5, Keypad6, Keypad7,
    Keypad8, Keypad9, KeypadPeriod, KeypadPlus, KeypadMinus, KeypadMultiply,
    KeypadDivide, KeypadEnter,

    // Keys that change what others do.
    LeftShift, RightShift, LeftControl, RightControl, LeftAlt, RightAlt,
    LeftSuper, RightSuper, CapsLock, NumLock, ScrollLock,

    // The rest.
    Escape, F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, Insert, Delete,
    Home, End, PageUp, PageDown, Up, Down, Left, Right, PrintScreen, Pause,
    Menu
  };

  /**
   * @brief The number of values of @ref Key, with @ref Key::None.
   */
  inline constexpr Size KeyCount = static_cast<Size>(Key::Menu) + 1;

  /**
   * @brief Returns a key's name, for people to read.
   * @param key The key.
   * @return The name, such as `Page Up`.
   */
  [[nodiscard]] const char* GetKeyName(Key key);
}

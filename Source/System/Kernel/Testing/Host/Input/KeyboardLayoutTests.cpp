/**
 * @file System/Kernel/Testing/Host/Input/KeyboardLayoutTests.cpp
 * @brief Implements tests for the @ref Kernel::KeyboardLayout.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Input/KeyboardLayout.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief Returns what a range of keys types on a US keyboard.
   * @param first The first key.
   * @param last The last key.
   * @param modifiers The modifiers in effect.
   * @return The characters, without those of keys that type nothing.
   */
  std::string TypeKeys(Key first, Key last, const KeyModifiers& modifiers) {
    std::string text;

    for (
      Size key = static_cast<Size>(first);
      key <= static_cast<Size>(last);
      ++key
    ) {
      char character =
        USKeyboardLayout.GetCharacter(static_cast<Key>(key), modifiers);

      if (character != '\0') {
        text += character;
      }
    }

    return text;
  }
}

TEST(KeyboardLayoutTypesCharacters) {
  KeyModifiers none;
  KeyModifiers shift {
    .Shift = true
  };

  Expect(TypeKeys(Key::A, Key::Z, none) == "abcdefghijklmnopqrstuvwxyz");
  Expect(TypeKeys(Key::A, Key::Z, shift) == "ABCDEFGHIJKLMNOPQRSTUVWXYZ");
  Expect(TypeKeys(Key::Digit0, Key::Digit9, none) == "0123456789");
  Expect(TypeKeys(Key::Digit0, Key::Digit9, shift) == ")!@#$%^&*(");
  Expect(TypeKeys(Key::Minus, Key::Backspace, none) == "-=[]\\;'`,./ \n\t\b");
  Expect(TypeKeys(Key::Minus, Key::Backspace, shift) == "_+{}|:\"~<>? \n\t\b");
}

TEST(KeyboardLayoutCapsLockSwapsOnlyLetters) {
  KeyModifiers caps {
    .CapsLock = true
  };
  KeyModifiers both {
    .Shift = true,
    .CapsLock = true
  };

  Expect(USKeyboardLayout.GetCharacter(Key::Q, caps) == 'Q');
  Expect(USKeyboardLayout.GetCharacter(Key::Q, both) == 'q');
  Expect(USKeyboardLayout.GetCharacter(Key::Digit1, caps) == '1');
  Expect(USKeyboardLayout.GetCharacter(Key::Digit1, both) == '!');
}

TEST(KeyboardLayoutNumLockTurnsOnTheDigitsOfTheNumberBlock) {
  KeyModifiers none;
  KeyModifiers numLock {
    .NumLock = true
  };

  Expect(TypeKeys(Key::Keypad0, Key::KeypadEnter, none) == "+-*/\n");
  Expect(
    TypeKeys(Key::Keypad0, Key::KeypadEnter, numLock) == "0123456789.+-*/\n"
  );
}

TEST(KeyboardLayoutTypesNothingForOtherKeys) {
  KeyModifiers control {
    .Control = true
  };
  KeyModifiers alt {
    .Alt = true
  };

  Expect(TypeKeys(Key::LeftShift, Key::Menu, KeyModifiers {}).empty());
  Expect(TypeKeys(Key::None, Key::None, KeyModifiers {}).empty());
  Expect(TypeKeys(Key::A, Key::KeypadEnter, control).empty());
  Expect(TypeKeys(Key::A, Key::KeypadEnter, alt).empty());
}

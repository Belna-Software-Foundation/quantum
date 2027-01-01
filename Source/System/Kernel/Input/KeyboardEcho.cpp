/**
 * @file System/Kernel/Input/KeyboardEcho.cpp
 * @brief Implements the work of showing on the console what is typed.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/Console.hpp>
#include <Input/KeyboardEcho.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Returns the number of characters in a string.
     * @param text The string.
     * @return The number, without the `\0`.
     */
    Size GetLength(const char* text) {
      Size length = 0;

      while (text[length] != '\0') {
        ++length;
      }

      return length;
    }

    /**
     * @brief Tells whether a key only changes what others do.
     * @param key The key.
     * @return `true` for Shift, Control, Alt, Super and the lock keys.
     */
    bool IsModifier(Key key) {
      return Key::LeftShift <= key && key <= Key::ScrollLock;
    }
  }

  void KeyboardEcho::Run() {
    for (;;) {
      Show(Source.Read());
    }
  }

  void KeyboardEcho::Show(const KeyEvent& event) {
    if (!event.IsPressed || IsModifier(event.Code)) {
      return;
    } else if (event.Character == '\0' || event.Character == '\t') {
      // A tab's width depends on where it starts, so Backspace could not
      // erase it.
      ShowName(event);
    } else {
      ShowCharacter(event.Character);
    }
  }

  void KeyboardEcho::ShowCharacter(char character) {
    if (character == '\n') {
      LineLength = 0;

      PrintLine();
    } else if (character != '\b') {
      ++LineLength;

      Put(character);
    } else if (LineLength > 0) {
      --LineLength;

      Print("\b \b");
    }
  }

  void KeyboardEcho::ShowName(const KeyEvent& event) {
    const char* control = event.Modifiers.Control ? "Control+" : "";
    const char* alt = event.Modifiers.Alt ? "Alt+" : "";
    const char* name = GetKeyName(event.Code);

    LineLength += GetLength(control) + GetLength(alt) + GetLength(name) + 2;

    Print("[%s%s%s]", control, alt, name);
  }
}

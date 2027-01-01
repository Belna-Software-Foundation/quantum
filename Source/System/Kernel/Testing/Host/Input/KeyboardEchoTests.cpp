/**
 * @file System/Kernel/Testing/Host/Input/KeyboardEchoTests.cpp
 * @brief Implements tests for the @ref Kernel::KeyboardEcho.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Input/KeyboardEcho.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Console/ConsoleCapture.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Makes the event of a key press.
   * @param key The key.
   * @param character The character it types.
   * @return The event.
   */
  KeyEvent Press(Key key, char character = '\0') {
    KeyEvent event;

    event.Code = key;
    event.IsPressed = true;
    event.Character = character;

    return event;
  }
}

TEST(KeyboardEchoShowsCharactersAndNames) {
  CapturingSink& capture = GetCapture();
  KeyboardEcho echo(KernelKeyboard);
  KeyEvent copy = Press(Key::C);
  KeyEvent released;

  copy.Modifiers.Control = true;
  copy.Modifiers.Alt = true;
  released.Code = Key::A;

  echo.Show(Press(Key::LeftShift));
  echo.Show(Press(Key::A, 'A'));
  echo.Show(released);
  echo.Show(Press(Key::PageUp));
  echo.Show(Press(Key::Tab, '\t'));
  echo.Show(copy);
  echo.Show(Press(Key::Enter, '\n'));

  Expect(capture.Take() == "A[Page Up][Tab][Control+Alt+C]\n");
}

TEST(KeyboardEchoErasesOnlyItsOwnLine) {
  CapturingSink& capture = GetCapture();
  KeyboardEcho echo(KernelKeyboard);

  echo.Show(Press(Key::A, 'a'));
  echo.Show(Press(Key::Enter, '\n'));
  echo.Show(Press(Key::Backspace, '\b'));

  Expect(capture.Take() == "a\n");

  // "[Up]" is 4 characters, so the fifth Backspace has nothing to erase.
  echo.Show(Press(Key::Up));

  for (int press = 0; press < 5; ++press) {
    echo.Show(Press(Key::Backspace, '\b'));
  }

  Expect(capture.Take() == "[Up]\b \b\b \b\b \b\b \b");
}

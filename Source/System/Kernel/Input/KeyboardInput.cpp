/**
 * @file System/Kernel/Input/KeyboardInput.cpp
 * @brief Implements the keyboard input that threads read.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Input/KeyboardInput.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  KeyboardInput KernelKeyboard(USKeyboardLayout);

  Result<void> KeyboardInput::Attach(KeyboardDevice& device) {
    device.SetListener(*this);

    return device.Start();
  }

  KeyEvent KeyboardInput::Read() {
    SpinlockGuard guard(Lock);

    while (Events.IsEmpty()) {
      NotEmpty.Wait();
    }

    return Events.Take();
  }

  Result<KeyEvent> KeyboardInput::TryRead() {
    SpinlockGuard guard(Lock);

    return Events.IsEmpty()
      ? Result<KeyEvent>::Failure(Error::NotFound)
      : Result<KeyEvent>::Success(Events.Take());
  }

  void KeyboardInput::HandleKey(const KeyMovement& movement) {
    KeyEvent event = Interpret(movement);
    SpinlockGuard guard(Lock);

    if (Events.Add(event)) {
      NotEmpty.WakeOne();
    }
  }

  KeyEvent KeyboardInput::Interpret(const KeyMovement& movement) {
    KeyEvent event {movement};
    Size index = static_cast<Size>(event.Code);

    event.IsRepeat = event.IsPressed && HeldKeys.IsSet(index);

    if (event.IsPressed) {
      HeldKeys.Set(index);
    } else {
      HeldKeys.Clear(index);
    }

    if (event.IsPressed && !event.IsRepeat) {
      CapsLock = CapsLock != (event.Code == Key::CapsLock);
      NumLock = NumLock != (event.Code == Key::NumLock);
    }

    event.Modifiers = {
      .Shift = IsHeld(Key::LeftShift) || IsHeld(Key::RightShift),
      .Control = IsHeld(Key::LeftControl) || IsHeld(Key::RightControl),
      .Alt = IsHeld(Key::LeftAlt) || IsHeld(Key::RightAlt),
      .CapsLock = CapsLock,
      .NumLock = NumLock
    };

    if (event.IsPressed) {
      event.Character = Layout.GetCharacter(event.Code, event.Modifiers);
    }

    return event;
  }

  bool KeyboardInput::IsHeld(Key key) const {
    return HeldKeys.IsSet(static_cast<Size>(key));
  }
}

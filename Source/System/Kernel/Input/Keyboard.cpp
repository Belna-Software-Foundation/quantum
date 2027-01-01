/**
 * @file System/Kernel/Input/Keyboard.cpp
 * @brief Implements the keyboard that threads read keys from.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Input/Keyboard.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  Keyboard KernelKeyboard(USKeyboardLayout);

  Result<void> Keyboard::Start() {
    Result<void> initialized = Arch::KernelKeyboardController.Initialize();

    if (initialized) {
      KernelInterrupts.SetHandler(
        Arch::KeyboardController::InterruptLine,
        *this
      );
    }

    return initialized;
  }

  KeyEvent Keyboard::Read() {
    SpinlockGuard guard(Lock);

    while (Events.IsEmpty()) {
      NotEmpty.Wait();
    }

    return Events.Take();
  }

  Result<KeyEvent> Keyboard::TryRead() {
    SpinlockGuard guard(Lock);

    return Events.IsEmpty()
      ? Result<KeyEvent>::Failure(Error::NotFound)
      : Result<KeyEvent>::Success(Events.Take());
  }

  void Keyboard::HandleInterrupt() {
    Result<UInt8> scanCode = Arch::KernelKeyboardController.ReadScanCode();

    if (scanCode) {
      KeyEvent event = Decoder.Decode(scanCode.GetValue());

      if (event.Code != Key::None) {
        Complete(event);

        SpinlockGuard guard(Lock);

        if (Events.Add(event)) {
          NotEmpty.WakeOne();
        }
      }
    }
  }

  void Keyboard::Complete(KeyEvent& event) {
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
  }

  bool Keyboard::IsHeld(Key key) const {
    return HeldKeys.IsSet(static_cast<Size>(key));
  }
}

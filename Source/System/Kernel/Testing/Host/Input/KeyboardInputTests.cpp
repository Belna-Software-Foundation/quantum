/**
 * @file System/Kernel/Testing/Host/Input/KeyboardInputTests.cpp
 * @brief Implements tests for the @ref Kernel::KeyboardInput.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <string>

#include <Input/KeyboardInput.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeKeyboardDevice.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Keyboard input with a device attached to it.
   */
  struct KeyboardMachine {
      /**
       * @brief The device.
       */
      FakeKeyboardDevice Device;

      /**
       * @brief The input under test.
       */
      KeyboardInput Keys {USKeyboardLayout};

      /**
       * @brief Attaches the device.
       */
      KeyboardMachine() {
        Expect(Keys.Attach(Device).HasValue());
      }

      /**
       * @brief Presses and releases a key.
       * @param key The key.
       */
      void Type(Key key) {
        Device.Press(key);
        Device.Release(key);
      }

      /**
       * @brief Takes every stored event.
       * @return The characters they typed.
       */
      std::string ReadText() {
        std::string text;

        while (Result<KeyEvent> event = Keys.TryRead()) {
          if (event.GetValue().Character != '\0') {
            text += event.GetValue().Character;
          }
        }

        return text;
      }
  };
}

TEST(KeyboardInputReportsPressesAndReleases) {
  KeyboardMachine machine;

  Expect(machine.Keys.TryRead().HasError());

  machine.Device.Press(Key::A);
  machine.Device.Press(Key::A);
  machine.Device.Release(Key::A);

  KeyEvent pressed = machine.Keys.Read();
  KeyEvent repeated = machine.Keys.Read();
  KeyEvent released = machine.Keys.Read();

  Expect(pressed.Code == Key::A && pressed.IsPressed && !pressed.IsRepeat);
  Expect(pressed.Character == 'a');
  Expect(repeated.Code == Key::A && repeated.IsPressed && repeated.IsRepeat);
  Expect(repeated.Character == 'a');
  Expect(released.Code == Key::A && !released.IsPressed && !released.IsRepeat);
  Expect(released.Character == '\0');
  Expect(machine.Keys.TryRead().HasError());
}

TEST(KeyboardInputAppliesShiftWhileEitherIsHeld) {
  KeyboardMachine machine;

  machine.Device.Press(Key::LeftShift);
  machine.Device.Press(Key::RightShift);
  machine.Type(Key::A);
  machine.Device.Release(Key::LeftShift);
  machine.Type(Key::A);
  machine.Device.Release(Key::RightShift);
  machine.Type(Key::A);

  Expect(machine.ReadText() == "AAa");
}

TEST(KeyboardInputTurnsLocksOnAndOff) {
  KeyboardMachine machine;

  // Held down, Caps Lock reports more presses, which must not count.
  machine.Device.Press(Key::CapsLock);
  machine.Device.Press(Key::CapsLock);
  machine.Type(Key::CapsLock);
  machine.Type(Key::A);
  machine.Type(Key::CapsLock);
  machine.Type(Key::A);

  Expect(machine.ReadText() == "Aa");

  machine.Type(Key::Keypad7);
  machine.Type(Key::NumLock);
  machine.Type(Key::Keypad7);
  machine.Type(Key::NumLock);
  machine.Type(Key::Keypad7);

  Expect(machine.ReadText() == "77");
}

TEST(KeyboardInputReportsModifiers) {
  KeyboardMachine machine;

  machine.Device.Press(Key::RightControl);
  machine.Device.Press(Key::C);

  Expect(machine.Keys.Read().Modifiers.Control);

  KeyEvent event = machine.Keys.Read();

  Expect(event.Code == Key::C);
  Expect(event.Modifiers.Control);
  Expect(!event.Modifiers.Shift && !event.Modifiers.Alt);
  Expect(event.Character == '\0');
}

TEST(KeyboardInputLosesEventsButNotModifiersWhenFull) {
  KeyboardMachine machine;

  for (Size event = 0; event < KeyboardInput::EventCapacity; ++event) {
    machine.Device.Press(Key::A);
  }

  // Shift is pressed while there is no room.
  machine.Device.Press(Key::LeftShift);
  machine.Device.Press(Key::B);

  Expect(machine.ReadText() == std::string(KeyboardInput::EventCapacity, 'a'));

  machine.Device.Press(Key::C);

  Expect(machine.ReadText() == "C");
}

TEST(KeyboardInputReadWaitsForAKey) {
  SchedulerMachine scheduler;
  KeyboardMachine machine;
  int interrupts = 0;

  scheduler.Boot();
  scheduler.SetIdleInterrupt([&] {
    ++interrupts;

    // The first interrupt completes no key.
    if (interrupts == 2) {
      machine.Device.Press(Key::Up);
    }
  });

  Expect(machine.Keys.Read().Code == Key::Up);
  Expect(interrupts == 2);
}

TEST(KeyboardInputTakesKeysOfEveryDevice) {
  KeyboardMachine machine;
  FakeKeyboardDevice second;

  // Nobody listens yet.
  second.Press(Key::B);

  Assert(machine.Keys.Attach(second).HasValue());

  second.Press(Key::LeftShift);
  machine.Type(Key::A);
  second.Release(Key::LeftShift);
  second.Press(Key::B);

  Expect(machine.ReadText() == "Ab");
}

TEST(KeyboardInputReportsADeviceThatDoesNotStart) {
  KeyboardInput input(USKeyboardLayout);
  FakeKeyboardDevice device;

  device.IsPresent = false;

  Expect(input.Attach(device).GetError() == Error::NotFound);
  Expect(device.GetState() == DeviceState::Failed);

  device.IsPresent = true;

  Expect(input.Attach(device).HasValue());
  ExpectPanic(static_cast<void>(input.Attach(device)));
}

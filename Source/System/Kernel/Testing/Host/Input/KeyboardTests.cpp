/**
 * @file System/Kernel/Testing/Host/Input/KeyboardTests.cpp
 * @brief Implements tests for the @ref Kernel::Keyboard.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <initializer_list>
#include <string>

#include <Arch.hpp>
#include <Input/Keyboard.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeKeyboardController.hpp>
#include <Testing/Host/Threads/SchedulerMachine.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Sends bytes to a keyboard, each with its interrupt.
   * @param keyboard The keyboard.
   * @param scanCodes The bytes.
   */
  void Send(Keyboard& keyboard, std::initializer_list<UInt8> scanCodes) {
    for (UInt8 scanCode : scanCodes) {
      SendFakeScanCode(scanCode);
      keyboard.HandleInterrupt();
    }
  }

  /**
   * @brief Takes every stored event.
   * @param keyboard The keyboard.
   * @return The characters they typed.
   */
  std::string ReadText(Keyboard& keyboard) {
    std::string text;

    while (Result<KeyEvent> event = keyboard.TryRead()) {
      if (event.GetValue().Character != '\0') {
        text += event.GetValue().Character;
      }
    }

    return text;
  }
}

TEST(KeyboardReportsPressesAndReleases) {
  Keyboard keyboard(USKeyboardLayout);

  Expect(keyboard.TryRead().HasError());

  Send(keyboard, {0x1E, 0x1E, 0x9E});

  KeyEvent pressed = keyboard.Read();
  KeyEvent repeated = keyboard.Read();
  KeyEvent released = keyboard.Read();

  Expect(pressed.Code == Key::A && pressed.IsPressed && !pressed.IsRepeat);
  Expect(pressed.Character == 'a');
  Expect(repeated.Code == Key::A && repeated.IsPressed && repeated.IsRepeat);
  Expect(repeated.Character == 'a');
  Expect(released.Code == Key::A && !released.IsPressed && !released.IsRepeat);
  Expect(released.Character == '\0');
  Expect(keyboard.TryRead().HasError());
}

TEST(KeyboardAppliesShiftWhileEitherIsHeld) {
  Keyboard keyboard(USKeyboardLayout);

  // Both Shifts down, then one after the other up, with an A after each.
  Send(keyboard, {0x2A, 0x36, 0x1E, 0xAA, 0x1E, 0xB6, 0x1E});

  Expect(ReadText(keyboard) == "AAa");
}

TEST(KeyboardTurnsLocksOnAndOff) {
  Keyboard keyboard(USKeyboardLayout);

  // Held down, Caps Lock sends more presses, which must not count.
  Send(keyboard, {0x3A, 0x3A, 0x3A, 0xBA, 0x1E, 0x3A, 0xBA, 0x1E});

  Expect(ReadText(keyboard) == "Aa");

  Send(keyboard, {0x47, 0x45, 0xC5, 0x47, 0x45, 0xC5, 0x47});

  Expect(ReadText(keyboard) == "77");
}

TEST(KeyboardReportsModifiers) {
  Keyboard keyboard(USKeyboardLayout);

  // The right Control key, then C.
  Send(keyboard, {0xE0, 0x1D, 0x2E});

  Expect(keyboard.Read().Modifiers.Control);

  KeyEvent event = keyboard.Read();

  Expect(event.Code == Key::C);
  Expect(event.Modifiers.Control);
  Expect(!event.Modifiers.Shift && !event.Modifiers.Alt);
  Expect(event.Character == '\0');
}

TEST(KeyboardLosesEventsButNotModifiersWhenFull) {
  Keyboard keyboard(USKeyboardLayout);

  for (Size event = 0; event < Keyboard::EventCapacity; ++event) {
    Send(keyboard, {0x1E});
  }

  // Shift is pressed while there is no room.
  Send(keyboard, {0x2A, 0x30});

  Expect(ReadText(keyboard) == std::string(Keyboard::EventCapacity, 'a'));

  Send(keyboard, {0x2E});

  Expect(ReadText(keyboard) == "C");
}

TEST(KeyboardIgnoresAnInterruptWithoutAByte) {
  Keyboard keyboard(USKeyboardLayout);

  keyboard.HandleInterrupt();

  Expect(keyboard.TryRead().HasError());
}

TEST(KeyboardReadWaitsForAnInterrupt) {
  SchedulerMachine machine;
  Keyboard keyboard(USKeyboardLayout);
  int interrupts = 0;

  machine.Boot();
  machine.SetIdleInterrupt([&] {
    ++interrupts;

    // The first byte alone is no key.
    Send(keyboard, {static_cast<UInt8>(interrupts == 1 ? 0xE0 : 0x48)});
  });

  Expect(keyboard.Read().Code == Key::Up);
  Expect(interrupts == 2);
}

TEST(KeyboardStartHandlesItsInterruptLine) {
  Keyboard keyboard(USKeyboardLayout);
  UInt32 line = Arch::KeyboardController::InterruptLine;

  Arch::KernelInterruptController.Initialize();
  SetFakeKeyboardControllerPresent(false);

  Expect(keyboard.Start().HasError());
  Expect(!KernelInterrupts.HasHandler(line));

  SetFakeKeyboardControllerPresent(true);

  Assert(keyboard.Start().HasValue());
  Expect(!Arch::KernelInterruptController.IsMasked(line));

  SendFakeScanCode(0x1E);
  Arch::KernelInterruptController.HandleInterrupt(line);

  Expect(ReadText(keyboard) == "a");

  KernelInterrupts.ClearHandler(line);
}

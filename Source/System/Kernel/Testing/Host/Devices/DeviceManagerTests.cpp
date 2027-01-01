/**
 * @file System/Kernel/Testing/Host/Devices/DeviceManagerTests.cpp
 * @brief Implements tests for @ref Kernel::Device and the
 *        @ref Kernel::DeviceManager.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Console/OutputDevice.hpp>
#include <Devices/DeviceManager.hpp>
#include <StringView.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeInterruptController.hpp>
#include <Testing/Host/Fakes/FakeKeyboardDevice.hpp>
#include <Testing/Host/Fakes/FakeTimer.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief An output device that keeps the last character.
   */
  class LastCharacterDevice final : public OutputDevice {
    public:
      /**
       * @brief Creates the device.
       */
      LastCharacterDevice() : OutputDevice("Last character") {}

      /**
       * @brief The last character written.
       */
      char Last = '\0';

      /**
       * @brief Keeps a character.
       * @param character The character.
       */
      void Put(char character) override {
        Last = character;
      }

    private:
      /**
       * @brief Does nothing, as there is no hardware.
       * @return Success.
       */
      [[nodiscard]] Result<void> Initialize() override {
        return Result<void>::Success();
      }
  };
}

TEST(DeviceKeepsTrackOfItsState) {
  FakeTimer timer;

  Expect(timer.GetName() == StringView("Fake timer"));
  Expect(timer.GetState() == DeviceState::Stopped);

  timer.IsPresent = false;

  Expect(timer.Start().GetError() == Error::NotFound);
  Expect(timer.GetState() == DeviceState::Failed);

  timer.IsPresent = true;

  Expect(timer.Start().HasValue());
  Expect(timer.GetState() == DeviceState::Running);
}

TEST(DevicePanicsWhenChangedWhileRunning) {
  FakeTimer timer;

  timer.SetFrequency(100);

  Assert(timer.Start().HasValue());

  ExpectPanic(static_cast<void>(timer.Start()));
  ExpectPanic(timer.SetFrequency(200));
  Expect(timer.GetFrequency() == 100);
}

TEST(DeviceManagerKeepsDevicesInOrder) {
  DeviceManager manager;
  FakeTimer timer;
  FakeKeyboardDevice keyboard;

  Expect(manager.GetCount() == 0);
  Expect(manager.GetFirst() == nullptr);

  manager.Add(timer);
  manager.Add(keyboard);

  Expect(manager.GetCount() == 2);
  Expect(manager.GetFirst() == &timer);
  Expect(manager.GetNext(timer) == &keyboard);
  Expect(manager.GetNext(keyboard) == nullptr);
  Expect(timer.GetState() == DeviceState::Stopped);
}

TEST(DeviceManagerFindsDevicesByClass) {
  DeviceManager manager;
  FakeKeyboardDevice first;
  FakeInterruptController controller;
  LastCharacterDevice output;
  FakeKeyboardDevice second;

  manager.Add(first);
  manager.Add(controller);
  manager.Add(output);
  manager.Add(second);

  Expect(manager.FindFirst<KeyboardDevice>() == &first);
  Expect(manager.FindNext<KeyboardDevice>(first) == &second);
  Expect(manager.FindNext<KeyboardDevice>(second) == nullptr);
  Expect(manager.FindFirst<InterruptControllerDevice>() == &controller);
  Expect(manager.FindFirst<TimerDevice>() == nullptr);

  // The sink is a second base class, at another address than the device.
  OutputDevice* found = manager.FindFirst<OutputDevice>();

  Assert(found != nullptr);

  IOutputSink& sink = *found;

  sink.Put('x');

  Expect(output.Last == 'x');
  Expect(manager.FindNext(*found) == nullptr);
}

TEST(DeviceManagerPanicsWithoutARequiredDevice) {
  DeviceManager manager;
  FakeTimer timer;

  manager.Add(timer);

  Expect(&manager.GetRequired<TimerDevice>() == &timer);
  ExpectPanic(static_cast<void>(manager.GetRequired<KeyboardDevice>()));
}

/**
 * @file System/Kernel/Testing/Host/Interrupts/InterruptDispatcherTests.cpp
 * @brief Implements tests for the @ref Kernel::InterruptDispatcher.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Interrupts/InterruptDispatcher.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeInterruptController.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A handler that counts its calls.
   */
  class CountingHandler final : public IInterruptHandler {
    public:
      /**
       * @brief The number of interrupts handled.
       */
      int Calls = 0;

      /**
       * @brief Counts the interrupt.
       */
      void HandleInterrupt() override {
        ++Calls;
      }
  };

  /**
   * @brief A handler that notes what the controller knows when it is called.
   */
  class ObservingHandler final : public IInterruptHandler {
    public:
      /**
       * @brief Creates the handler.
       * @param controller The controller to look at.
       */
      explicit ObservingHandler(const FakeInterruptController& controller)
        : Controller(controller) {}

      /**
       * @brief The interrupts begun when the handler was last called.
       */
      int BeginCount = 0;

      /**
       * @brief The interrupts ended when the handler was last called.
       */
      int EndCount = 0;

      /**
       * @brief Notes the counts.
       */
      void HandleInterrupt() override {
        BeginCount = Controller.BeginCount;
        EndCount = Controller.EndCount;
      }

    private:
      /**
       * @brief The controller to look at.
       */
      const FakeInterruptController& Controller;
  };

  /**
   * @brief A dispatcher that has started a controller.
   */
  struct InterruptMachine {
      /**
       * @brief The controller.
       */
      FakeInterruptController Controller;

      /**
       * @brief The dispatcher under test.
       */
      InterruptDispatcher Interrupts;

      /**
       * @brief Starts the controller.
       */
      InterruptMachine() {
        Interrupts.Start(Controller);
      }
  };
}

TEST(InterruptDispatcherCallsTheLinesHandler) {
  InterruptMachine machine;
  CountingHandler timer;
  CountingHandler keyboard;

  machine.Interrupts.SetHandler(0, timer);
  machine.Interrupts.SetHandler(1, keyboard);
  machine.Interrupts.HandleInterrupt(0);
  machine.Interrupts.HandleInterrupt(0);
  machine.Interrupts.HandleInterrupt(1);

  Expect(timer.Calls == 2);
  Expect(keyboard.Calls == 1);
  Expect(machine.Interrupts.GetHandledCount(0) == 2);
  Expect(machine.Interrupts.GetHandledCount(1) == 1);
  Expect(machine.Interrupts.GetUnhandledCount() == 0);
}

TEST(InterruptDispatcherCountsInterruptsWithNoHandler) {
  InterruptMachine machine;

  machine.Interrupts.HandleInterrupt(5);
  machine.Interrupts.HandleInterrupt(15);

  Expect(machine.Interrupts.GetUnhandledCount() == 2);
  Expect(machine.Interrupts.GetHandledCount(5) == 0);
  Expect(machine.Controller.EndCount == 2);
}

TEST(InterruptDispatcherEndsAnInterruptAfterItsHandler) {
  InterruptMachine machine;
  ObservingHandler handler(machine.Controller);

  machine.Interrupts.SetHandler(3, handler);
  machine.Interrupts.HandleInterrupt(3);

  Expect(handler.BeginCount == 1);
  Expect(handler.EndCount == 0);
  Expect(machine.Controller.EndCount == 1);
}

TEST(InterruptDispatcherIgnoresSpuriousInterrupts) {
  InterruptMachine machine;
  CountingHandler handler;

  machine.Interrupts.SetHandler(7, handler);
  machine.Controller.IsSpurious = true;
  machine.Interrupts.HandleInterrupt(7);

  Expect(handler.Calls == 0);
  Expect(machine.Interrupts.GetSpuriousCount() == 1);
  Expect(machine.Interrupts.GetHandledCount(7) == 0);
  Expect(machine.Interrupts.GetUnhandledCount() == 0);
  Expect(machine.Controller.EndCount == 0);
}

TEST(InterruptDispatcherStopsCallingAClearedHandler) {
  InterruptMachine machine;
  CountingHandler first;
  CountingHandler second;

  machine.Interrupts.SetHandler(3, first);
  machine.Interrupts.HandleInterrupt(3);
  machine.Interrupts.ClearHandler(3);
  machine.Interrupts.HandleInterrupt(3);

  Expect(first.Calls == 1);
  Expect(!machine.Interrupts.HasHandler(3));
  Expect(machine.Interrupts.GetUnhandledCount() == 1);

  machine.Interrupts.SetHandler(3, second);
  machine.Interrupts.HandleInterrupt(3);

  Expect(machine.Interrupts.HasHandler(3));
  Expect(first.Calls == 1);
  Expect(second.Calls == 1);
}

TEST(InterruptDispatcherUnmasksALineOnlyWhileItHasAHandler) {
  InterruptMachine machine;
  CountingHandler handler;

  Expect(machine.Controller.IsMasked(6));

  machine.Interrupts.SetHandler(6, handler);

  Expect(!machine.Controller.IsMasked(6));
  Expect(machine.Controller.IsMasked(5));

  machine.Interrupts.ClearHandler(6);

  Expect(machine.Controller.IsMasked(6));
}

TEST(InterruptDispatcherLeavesInterruptsAsTheyWere) {
  InterruptMachine machine;
  CountingHandler handler;

  Arch::EnableInterrupts();
  machine.Interrupts.SetHandler(4, handler);

  Expect(Arch::AreInterruptsEnabled());

  Arch::DisableInterrupts();
  machine.Interrupts.ClearHandler(4);

  Expect(!Arch::AreInterruptsEnabled());

  Arch::EnableInterrupts();
}

TEST(InterruptDispatcherHasTheControllersLines) {
  FakeInterruptController controller(24);
  InterruptDispatcher dispatcher;
  CountingHandler handler;

  Expect(dispatcher.GetLineCount() == 0);
  ExpectPanic(dispatcher.SetHandler(0, handler));

  dispatcher.Start(controller);
  dispatcher.SetHandler(23, handler);
  dispatcher.HandleInterrupt(23);

  Expect(dispatcher.GetLineCount() == 24);
  Expect(handler.Calls == 1);
  ExpectPanic(dispatcher.SetHandler(24, handler));
}

TEST(InterruptDispatcherPanicsWithoutAUsableController) {
  FakeInterruptController tooLarge(InterruptDispatcher::MaximumLineCount + 1);
  FakeInterruptController missing;
  FakeInterruptController second;
  InterruptDispatcher dispatcher;
  InterruptMachine machine;

  missing.IsPresent = false;

  ExpectPanic(dispatcher.Start(tooLarge));
  ExpectPanic(dispatcher.Start(missing));
  ExpectPanic(machine.Interrupts.Start(second));
}

TEST(InterruptDispatcherPanicsOnMisuse) {
  InterruptMachine machine;
  CountingHandler handler;
  UInt32 lineCount = machine.Interrupts.GetLineCount();

  machine.Interrupts.SetHandler(2, handler);

  ExpectPanic(machine.Interrupts.SetHandler(2, handler));
  ExpectPanic(machine.Interrupts.SetHandler(lineCount, handler));
  ExpectPanic(machine.Interrupts.ClearHandler(4));
  ExpectPanic(machine.Interrupts.HandleInterrupt(lineCount));
  ExpectPanic(static_cast<void>(machine.Interrupts.HasHandler(lineCount)));
  ExpectPanic(
    static_cast<void>(machine.Interrupts.GetHandledCount(lineCount))
  );
}

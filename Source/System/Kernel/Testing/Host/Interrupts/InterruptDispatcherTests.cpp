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

using namespace Kernel;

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
}

TEST(InterruptDispatcherCallsTheLinesHandler) {
  InterruptDispatcher dispatcher;
  CountingHandler timer;
  CountingHandler keyboard;

  dispatcher.SetHandler(0, timer);
  dispatcher.SetHandler(1, keyboard);
  dispatcher.Dispatch(0);
  dispatcher.Dispatch(0);
  dispatcher.Dispatch(1);

  Expect(timer.Calls == 2);
  Expect(keyboard.Calls == 1);
  Expect(dispatcher.GetHandledCount(0) == 2);
  Expect(dispatcher.GetHandledCount(1) == 1);
  Expect(dispatcher.GetUnhandledCount() == 0);
}

TEST(InterruptDispatcherCountsInterruptsWithNoHandler) {
  InterruptDispatcher dispatcher;

  dispatcher.Dispatch(5);
  dispatcher.Dispatch(15);

  Expect(dispatcher.GetUnhandledCount() == 2);
  Expect(dispatcher.GetHandledCount(5) == 0);
}

TEST(InterruptDispatcherStopsCallingAClearedHandler) {
  InterruptDispatcher dispatcher;
  CountingHandler first;
  CountingHandler second;

  dispatcher.SetHandler(3, first);
  dispatcher.Dispatch(3);
  dispatcher.ClearHandler(3);
  dispatcher.Dispatch(3);

  Expect(first.Calls == 1);
  Expect(!dispatcher.HasHandler(3));
  Expect(dispatcher.GetUnhandledCount() == 1);

  dispatcher.SetHandler(3, second);
  dispatcher.Dispatch(3);

  Expect(dispatcher.HasHandler(3));
  Expect(first.Calls == 1);
  Expect(second.Calls == 1);
}

TEST(InterruptDispatcherUnmasksALineOnlyWhileItHasAHandler) {
  InterruptDispatcher dispatcher;
  CountingHandler handler;

  Arch::KernelInterruptController.Initialize();

  Expect(Arch::KernelInterruptController.IsMasked(6));

  dispatcher.SetHandler(6, handler);

  Expect(!Arch::KernelInterruptController.IsMasked(6));
  Expect(Arch::KernelInterruptController.IsMasked(5));

  dispatcher.ClearHandler(6);

  Expect(Arch::KernelInterruptController.IsMasked(6));
}

TEST(InterruptDispatcherLeavesInterruptsAsTheyWere) {
  InterruptDispatcher dispatcher;
  CountingHandler handler;

  Arch::EnableInterrupts();
  dispatcher.SetHandler(4, handler);

  Expect(Arch::AreInterruptsEnabled());

  Arch::DisableInterrupts();
  dispatcher.ClearHandler(4);

  Expect(!Arch::AreInterruptsEnabled());

  Arch::EnableInterrupts();
}

TEST(InterruptDispatcherPanicsOnMisuse) {
  InterruptDispatcher dispatcher;
  CountingHandler handler;
  UInt32 lineCount = InterruptDispatcher::LineCount;

  dispatcher.SetHandler(2, handler);

  ExpectPanic(dispatcher.SetHandler(2, handler));
  ExpectPanic(dispatcher.SetHandler(lineCount, handler));
  ExpectPanic(dispatcher.ClearHandler(4));
  ExpectPanic(dispatcher.Dispatch(lineCount));
  ExpectPanic(static_cast<void>(dispatcher.HasHandler(lineCount)));
  ExpectPanic(static_cast<void>(dispatcher.GetHandledCount(lineCount)));
}

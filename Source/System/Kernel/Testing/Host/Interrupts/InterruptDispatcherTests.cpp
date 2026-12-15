/**
 * @file System/Kernel/Testing/Host/Interrupts/InterruptDispatcherTests.cpp
 * @brief Implements tests for the @ref Kernel::InterruptDispatcher.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Interrupts/InterruptDispatcher.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief A handler that counts its calls in the `int` its context points
   *        to.
   * @param context The counter.
   */
  void CountCall(void* context) {
    ++*static_cast<int*>(context);
  }

  /**
   * @brief A handler that does nothing.
   * @param context Unused.
   */
  void Ignore(void* context) {
    static_cast<void>(context);
  }
}

TEST(InterruptDispatcherCallsTheLinesHandlerWithItsContext) {
  InterruptDispatcher dispatcher;
  int timerCalls = 0;
  int keyboardCalls = 0;

  dispatcher.SetHandler(0, CountCall, &timerCalls);
  dispatcher.SetHandler(1, CountCall, &keyboardCalls);
  dispatcher.Dispatch(0);
  dispatcher.Dispatch(0);
  dispatcher.Dispatch(1);

  Expect(timerCalls == 2);
  Expect(keyboardCalls == 1);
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
  int calls = 0;

  dispatcher.SetHandler(3, CountCall, &calls);
  dispatcher.Dispatch(3);
  dispatcher.ClearHandler(3);
  dispatcher.Dispatch(3);

  Expect(calls == 1);
  Expect(!dispatcher.HasHandler(3));
  Expect(dispatcher.GetUnhandledCount() == 1);

  dispatcher.SetHandler(3, Ignore, nullptr);

  Expect(dispatcher.HasHandler(3));
}

TEST(InterruptDispatcherPanicsOnMisuse) {
  InterruptDispatcher dispatcher;
  UInt32 lineCount = InterruptDispatcher::LineCount;

  dispatcher.SetHandler(2, Ignore, nullptr);

  ExpectPanic(dispatcher.SetHandler(2, Ignore, nullptr));
  ExpectPanic(dispatcher.SetHandler(4, nullptr, nullptr));
  ExpectPanic(dispatcher.SetHandler(lineCount, Ignore, nullptr));
  ExpectPanic(dispatcher.ClearHandler(4));
  ExpectPanic(dispatcher.Dispatch(lineCount));
  ExpectPanic(static_cast<void>(dispatcher.HasHandler(lineCount)));
  ExpectPanic(static_cast<void>(dispatcher.GetHandledCount(lineCount)));
}

/**
 * @file System/Kernel/Testing/Host/Framework/TestFrameworkTests.cpp
 * @brief Implements tests for the test framework's own check macros.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Testing/Framework/Test.hpp>

namespace {
  /**
   * @brief How many times @ref CountCall has run.
   */
  int Calls = 0;

  /**
   * @brief Increments @ref Calls, to show that code after a passing check
   *        runs.
   */
  void CountCall() {
    ++Calls;
  }
}

TEST(ExpectAcceptsTrueConditions) {
  Expect(1 + 1 == 2);
}

TEST(AssertAcceptsTrueConditionsAndContinues) {
  Calls = 0;

  Assert(true);

  CountCall();

  Expect(Calls == 1);
}

TEST(ExpectPanicCatchesPanic) {
  ExpectPanic(Kernel::Panic("expected by the test"));
}

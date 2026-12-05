/**
 * @file System/Kernel/Tests/Host/Framework/TestFrameworkTests.cpp
 * @brief Tests for the test framework's own check macros.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Tests/Framework/Test.hpp>

namespace {
  /** @brief How many times `CountCall()` has run. */
  int KCalls = 0;

  /**
   * @brief Increments `KCalls`, to show that code after a passing check
   *        runs.
   */
  void CountCall() {
    ++KCalls;
  }
}

TEST(ExpectAcceptsTrueConditions) {
  Expect(1 + 1 == 2);
}

TEST(AssertAcceptsTrueConditionsAndContinues) {
  KCalls = 0;

  Assert(true);

  CountCall();

  Expect(KCalls == 1);
}

TEST(ExpectPanicCatchesPanic) {
  ExpectPanic(Kernel::Panic("expected by the test"));
}

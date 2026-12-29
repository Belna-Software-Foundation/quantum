/**
 * @file System/Kernel/Testing/Host/Sync/InterruptGuardTests.cpp
 * @brief Implements tests for @ref Kernel::InterruptGuard.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Sync/InterruptGuard.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(InterruptGuardDisablesInterruptsForItsLifetime) {
  Arch::EnableInterrupts();

  {
    InterruptGuard guard;

    Expect(!Arch::AreInterruptsEnabled());
  }

  Expect(Arch::AreInterruptsEnabled());
}

TEST(InterruptGuardsNest) {
  Arch::EnableInterrupts();

  {
    InterruptGuard outer;

    {
      InterruptGuard inner;

      Expect(!Arch::AreInterruptsEnabled());
    }

    Expect(!Arch::AreInterruptsEnabled());
  }

  Expect(Arch::AreInterruptsEnabled());
}

TEST(InterruptGuardLeavesInterruptsDisabledIfTheyWere) {
  Arch::DisableInterrupts();

  {
    InterruptGuard guard;

    Expect(!Arch::AreInterruptsEnabled());
  }

  Expect(!Arch::AreInterruptsEnabled());

  Arch::EnableInterrupts();
}

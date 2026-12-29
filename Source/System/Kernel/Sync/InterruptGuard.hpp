/**
 * @file System/Kernel/Sync/InterruptGuard.hpp
 * @brief Implements the scoped guard that keeps interrupts disabled.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Arch.hpp>

namespace Kernel {
  /**
   * @brief Keeps interrupts disabled on this processor for the guard's
   *        lifetime.
   * @details
   *   For a short piece of code that an interrupt handler must not run in the
   *   middle of. Guards nest: one created with interrupts already disabled
   *   leaves them disabled when it is destroyed.
   *
   *   It does not keep other processors out. Data they can reach as well needs
   *   a @ref Spinlock, which also disables interrupts while it is held.
   */
  class InterruptGuard {
    public:
      /**
       * @brief Disables interrupts, remembering whether they were enabled.
       */
      InterruptGuard() : WereEnabled(Arch::SaveAndDisableInterrupts()) {}

      /**
       * @brief Enables interrupts again if they were enabled when the guard
       *        was created.
       */
      ~InterruptGuard() {
        Arch::RestoreInterrupts(WereEnabled);
      }

      InterruptGuard(const InterruptGuard&) = delete;
      InterruptGuard& operator=(const InterruptGuard&) = delete;

    private:
      /**
       * @brief Whether interrupts were enabled when the guard was created.
       */
      bool WereEnabled;
  };
}

/**
 * @file System/Kernel/Sync/Spinlock.cpp
 * @brief Implements the spinlock that disables interrupts while held.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Sync/Spinlock.hpp>

namespace Kernel {
  void Spinlock::Lock() {
    bool wereEnabled = Arch::SaveAndDisableInterrupts();

    // Spin on a plain load and only retry the exchange once the lock looks
    // free, so waiters do not keep stealing the cache line from the holder.
    while (__atomic_exchange_n(&Locked, 1, __ATOMIC_ACQUIRE) != 0) {
      while (__atomic_load_n(&Locked, __ATOMIC_RELAXED) != 0) {
        Arch::SpinWaitHint();
      }
    }

    InterruptsWereEnabled = wereEnabled;
  }

  void Spinlock::Unlock() {
    bool restore = InterruptsWereEnabled;

    __atomic_store_n(&Locked, 0, __ATOMIC_RELEASE);
    Arch::RestoreInterrupts(restore);
  }
}

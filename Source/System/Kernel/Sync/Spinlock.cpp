/**
 * @file System/Kernel/Sync/Spinlock.cpp
 * @brief Implements the spinlock that disables interrupts while held.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Sync/Atomic.hpp>
#include <Sync/Spinlock.hpp>

namespace Kernel {
  void Spinlock::Lock() {
    bool wereEnabled = Arch::SaveAndDisableInterrupts();

    // Spin on a plain load and only retry the exchange once the lock looks
    // free, so waiters do not keep stealing the cache line from the holder.
    while (AtomicExchange(Locked, 1, MemoryOrder::Acquire) != 0) {
      while (AtomicLoad(Locked, MemoryOrder::Relaxed) != 0) {
        Arch::SpinWaitHint();
      }
    }

    InterruptsWereEnabled = wereEnabled;
  }

  void Spinlock::Unlock() {
    Arch::RestoreInterrupts(UnlockKeepingInterruptsDisabled());
  }

  bool Spinlock::UnlockKeepingInterruptsDisabled() {
    bool wereEnabled = InterruptsWereEnabled;

    AtomicStore(Locked, 0, MemoryOrder::Release);

    return wereEnabled;
  }

  bool Spinlock::IsLocked() const {
    return AtomicLoad(Locked, MemoryOrder::Relaxed) != 0;
  }
}

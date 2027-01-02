/**
 * @file System/Kernel/Testing/Host/Fakes/Spinlock.cpp
 * @brief Implements the host fake of @ref Kernel::Spinlock that yields instead
 *        of spinning.
 * @details Same lock word as the kernel's @ref Kernel::Spinlock, but waiters
 *          yield their host thread instead of spinning. ThreadSanitizer
 *          understands the operations in `Atomic.hpp`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch.hpp>
#include <Atomic.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/Scheduler.hpp>

namespace Kernel {
  void Spinlock::Lock() {
    bool wereEnabled = Arch::SaveAndDisableInterrupts();

    while (AtomicExchange(Locked, 1, MemoryOrder::Acquire) != 0) {
      std::this_thread::yield();
    }

    InterruptsWereEnabled = wereEnabled;
  }

  void Spinlock::Unlock() {
    bool wereEnabled = UnlockKeepingInterruptsDisabled();

    // The holder may have woken a thread that is more urgent.
    if (wereEnabled) {
      Scheduler::SwitchIfRequested();
    }

    Arch::RestoreInterrupts(wereEnabled);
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

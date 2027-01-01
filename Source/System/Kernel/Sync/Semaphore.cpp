/**
 * @file System/Kernel/Sync/Semaphore.cpp
 * @brief Implements the counter that threads wait on while it is 0.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Sync/Semaphore.hpp>
#include <Sync/SpinlockGuard.hpp>
#include <Threads/Thread.hpp>

namespace Kernel {
  void Semaphore::Acquire() {
    if (!Thread::CanWait()) {
      Panic("Semaphore: only threads with interrupts enabled can wait");
    } else {
      SpinlockGuard guard(StateLock);

      if (Count > 0) {
        --Count;
      } else {
        // No loop: only Release wakes threads, and the one it wakes gets the
        // permit without it ever being counted, so no other can take it.
        Waiting.Wait();
      }
    }
  }

  bool Semaphore::TryAcquire() {
    SpinlockGuard guard(StateLock);

    if (Count == 0) {
      return false;
    } else {
      --Count;

      return true;
    }
  }

  void Semaphore::Release() {
    SpinlockGuard guard(StateLock);

    if (Waiting.WakeOne() != nullptr) {
      return;
    } else if (Count == ~UInt32(0)) {
      Panic("Semaphore::Release: too many permits");
    } else {
      ++Count;
    }
  }
}

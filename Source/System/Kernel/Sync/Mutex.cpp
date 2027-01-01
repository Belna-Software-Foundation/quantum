/**
 * @file System/Kernel/Sync/Mutex.cpp
 * @brief Implements the lock that threads wait for without using the processor.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Sync/Mutex.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  void Mutex::Lock() {
    Thread& current = RequireThread();
    SpinlockGuard guard(StateLock);

    if (Owner == &current) {
      Panic("Mutex::Lock: the thread holds the mutex already");
    } else if (Owner == nullptr) {
      Owner = &current;
    } else {
      // Unlock makes this thread the owner before it wakes it.
      while (Owner != &current) {
        Waiting.Wait();
      }
    }
  }

  bool Mutex::TryLock() {
    Thread& current = RequireThread();
    SpinlockGuard guard(StateLock);

    if (Owner != nullptr) {
      return false;
    } else {
      Owner = &current;

      return true;
    }
  }

  void Mutex::Unlock() {
    SpinlockGuard guard(StateLock);

    if (Owner == nullptr || Owner != Thread::GetCurrent()) {
      Panic("Mutex::Unlock: the thread does not hold the mutex");
    } else {
      // Freeing the mutex instead would let this thread take it again before
      // the woken one runs, time after time.
      Owner = Waiting.WakeOne();
    }
  }

  Thread& Mutex::RequireThread() {
    if (!Thread::CanWait()) {
      Panic("Mutex: only threads with interrupts enabled can take one");
    } else {
      return *Thread::GetCurrent();
    }
  }
}

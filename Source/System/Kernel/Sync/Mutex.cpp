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
#include <Threads/Scheduler.hpp>

namespace Kernel {
  Spinlock Mutex::StateLock;

  void Mutex::Lock() {
    Thread& current = RequireThread();
    SpinlockGuard guard(StateLock);

    if (Owner == &current) {
      Panic("Mutex::Lock: the thread holds the mutex already");
    } else if (Owner == nullptr) {
      SetOwner(current);
    } else {
      LendPriority(current);

      current.AwaitedMutex = this;

      // Unlock makes this thread the owner when it wakes it.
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
      SetOwner(current);

      return true;
    }
  }

  void Mutex::Unlock() {
    SpinlockGuard guard(StateLock);

    if (Owner == nullptr || Owner != Thread::GetCurrent()) {
      Panic("Mutex::Unlock: the thread does not hold the mutex");
    } else {
      // Give back a lent priority first, so that the woken thread can turn out
      // to be the more urgent one.
      Owner->HeldMutexes.Remove(*this);
      UpdatePriority(*Owner);

      Owner = nullptr;

      // Leaving the mutex free instead would let this thread take it again
      // before the woken one runs, time after time.
      Thread* next = Waiting.WakeOne();

      if (next != nullptr) {
        SetOwner(*next);
        UpdatePriority(*next);
      }
    }
  }

  Thread& Mutex::RequireThread() {
    if (!Thread::CanWait()) {
      Panic("Mutex: only threads with interrupts enabled can take one");
    } else {
      return *Thread::GetCurrent();
    }
  }

  void Mutex::LendPriority(const Thread& current) {
    ThreadPriority priority = current.GetPriority();
    const Mutex* mutex = this;

    while (mutex != nullptr) {
      Thread& owner = *mutex->Owner;

      if (&owner == &current) {
        Panic("Mutex::Lock: the threads would wait for each other forever");
      } else {
        if (owner.GetPriority() < priority) {
          owner.GetScheduler().SetPriority(owner, priority);
        }

        mutex = owner.AwaitedMutex;
      }
    }
  }

  void Mutex::SetOwner(Thread& thread) {
    Owner = &thread;
    thread.AwaitedMutex = nullptr;
    thread.HeldMutexes.AddLast(*this);
  }

  void Mutex::UpdatePriority(Thread& thread) {
    ThreadPriority priority = thread.OwnPriority;
    const Mutex* held = thread.HeldMutexes.GetFirst();

    while (held != nullptr) {
      ThreadPriority highest = held->Waiting.GetHighestPriority();

      if (highest > priority) {
        priority = highest;
      }

      held = held->Next;
    }

    if (priority != thread.GetPriority()) {
      thread.GetScheduler().SetPriority(thread, priority);
    }
  }
}

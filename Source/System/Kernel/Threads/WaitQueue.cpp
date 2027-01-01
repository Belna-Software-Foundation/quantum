/**
 * @file System/Kernel/Threads/WaitQueue.cpp
 * @brief Implements the queue of threads that wait for something to happen.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Panic.hpp>
#include <Threads/Scheduler.hpp>
#include <Threads/WaitQueue.hpp>

namespace Kernel {
  void WaitQueue::Wait() {
    RequireLocked();

    Thread* current = Thread::GetCurrent();

    if (current == nullptr) {
      Panic("WaitQueue::Wait: the scheduler has not started");
    } else {
      Waiting.AddLast(*current);
      current->GetScheduler().Block(Lock);
    }
  }

  Thread* WaitQueue::WakeOne() {
    RequireLocked();

    Thread* thread = Waiting.GetFirst();

    if (thread != nullptr) {
      Waiting.Remove(*thread);
      thread->GetScheduler().Unblock(*thread);
    }

    return thread;
  }

  void WaitQueue::WakeAll() {
    RequireLocked();

    while (!IsEmpty()) {
      WakeOne();
    }
  }

  void WaitQueue::RequireLocked() const {
    if (!Lock.IsLocked()) {
      Panic("WaitQueue: the queue's lock is not held");
    }
  }
}

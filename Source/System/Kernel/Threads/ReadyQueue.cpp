/**
 * @file System/Kernel/Threads/ReadyQueue.cpp
 * @brief Implements the queue of all threads that are ready to run, which
 *        decides which one comes next and for how long.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Threads/ReadyQueue.hpp>

namespace Kernel {
  bool ReadyQueue::IsMoreUrgent(const Thread& ready, const Thread& running) {
    if (IsRealTime(ready.GetPriority())) {
      return ready.GetPriority() > running.GetPriority();
    } else {
      return
        !IsRealTime(running.GetPriority()) &&
        FairQueue::IsFarBehind(ready, running);
    }
  }

  void ReadyQueue::AddNew(Thread& thread) {
    thread.IsReady = true;

    if (IsRealTime(thread.GetPriority())) {
      RealTimeThreads.AddLast(thread);
    } else {
      FairThreads.AddNew(thread);
    }
  }

  void ReadyQueue::AddWoken(Thread& thread) {
    thread.IsReady = true;
    thread.TimeUsed = 0;

    if (IsRealTime(thread.GetPriority())) {
      RealTimeThreads.AddLast(thread);
    } else {
      FairThreads.Add(thread);
    }
  }

  void ReadyQueue::AddYielding(Thread& thread) {
    thread.IsReady = true;
    thread.TimeUsed = 0;

    if (IsRealTime(thread.GetPriority())) {
      RealTimeThreads.AddLast(thread);
    } else {
      FairThreads.AddYielding(thread);
    }
  }

  void ReadyQueue::AddInterrupted(Thread& thread) {
    bool isTurnOver = IsTurnOver(thread);

    thread.IsReady = true;

    if (isTurnOver) {
      thread.TimeUsed = 0;
    }

    if (!IsRealTime(thread.GetPriority())) {
      FairThreads.Add(thread);
    } else if (isTurnOver) {
      RealTimeThreads.AddLast(thread);
    } else {
      RealTimeThreads.AddFirst(thread);
    }
  }

  Thread* ReadyQueue::TakeNext() {
    Thread* next = RealTimeThreads.TakeFirst();

    if (next == nullptr) {
      next = FairThreads.TakeFirst();
    }

    if (next != nullptr) {
      next->IsReady = false;
    }

    return next;
  }

  void ReadyQueue::CountTime(Thread& running, UInt32 time) {
    UInt32 rest = MaximumTimeUsed - running.TimeUsed;

    running.TimeUsed += time < rest ? time : rest;

    // Also while the thread has been lent a real-time priority, or it could
    // save up time that way.
    if (!IsRealTime(running.OwnPriority)) {
      FairThreads.Charge(running, time);
    }
  }

  void ReadyQueue::SetPriority(Thread& thread, ThreadPriority priority) {
    if (!thread.IsReady) {
      thread.Priority = priority;
    } else {
      if (IsRealTime(thread.Priority)) {
        RealTimeThreads.Remove(thread);
      } else {
        FairThreads.Remove(thread);
      }

      thread.Priority = priority;

      if (IsRealTime(priority)) {
        RealTimeThreads.AddLast(thread);
      } else {
        FairThreads.Add(thread);
      }
    }
  }

  bool ReadyQueue::IsTurnOver(const Thread& running) const {
    ThreadPriority priority = running.GetPriority();
    UInt32 timeSlice = IsRealTime(priority)
      ? RealTimeQueue::GetTimeSlice(priority)
      : FairThreads.GetTimeSlice();

    // Turns end on a tick, and seldom start on one. Without the half, one that
    // is a moment too short on its last tick would take another.
    return
      running.TimeUsed + RunTimer::PartsPerTick / 2 >=
        timeSlice * RunTimer::PartsPerTick;
  }
}

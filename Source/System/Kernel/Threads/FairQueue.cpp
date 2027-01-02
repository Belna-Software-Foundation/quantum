/**
 * @file System/Kernel/Threads/FairQueue.cpp
 * @brief Implements the queue of the ready threads in the time-sharing band.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Threads/FairQueue.hpp>
#include <Threads/RunTimer.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief How much of the processor each priority gets, relative to the
     *        others.
     * @details Most get about 1.37 times as much as the one before.
     */
    constexpr UInt16 Weights[] = {
      1, 8, 16, 25, 36, 48, 64, 88, 121, 165, 225, 307, 420, 573, 783, 1024
    };

    static_assert(
      sizeof(Weights) / sizeof(Weights[0]) ==
        static_cast<Size>(ThreadPriority::RealTime),
      "every priority of the time-sharing band has a weight"
    );

    /**
     * @brief The virtual runtime of one tick with a weight of 1.
     * @details
     *   Large, so that dividing it by a weight loses nothing that matters: the
     *   result is off by less than one part in 1000 for every weight. 64 bits
     *   of virtual runtime still last for 500 years of ticks.
     */
    constexpr UInt32 TickScale = UInt32(1) << 20;

    /**
     * @brief Returns the virtual runtime of one tick.
     * @param priority
     *   The priority of the thread that ran. One of the real-time band, which
     *   another thread has lent it, counts like the highest of this band.
     * @return The virtual runtime, which is lower for higher priorities.
     */
    constexpr UInt32 GetTickCost(ThreadPriority priority) {
      if (IsRealTime(priority)) {
        return TickScale / Weights[static_cast<Size>(ThreadPriority::High)];
      } else {
        return TickScale / Weights[static_cast<Size>(priority)];
      }
    }

    /**
     * @brief How far below the floor a thread may be after waiting: four ticks
     *        of a thread with normal priority.
     */
    constexpr UInt64 WakeUpLead = 4 * GetTickCost(ThreadPriority::Normal);
  }

  UInt32 FairQueue::GetTimeSlice() const {
    UInt32 share = TargetLatency / (Threads.GetCount() + 1);

    return share < MinimumTimeSlice ? MinimumTimeSlice : share;
  }

  bool FairQueue::IsFarBehind(const Thread& ready, const Thread& running) {
    UInt64 margin = GetTickCost(ready.GetPriority());

    return ready.VirtualRuntime + margin < running.VirtualRuntime;
  }

  void FairQueue::Add(Thread& thread) {
    if (thread.VirtualRuntime + WakeUpLead < Floor) {
      thread.VirtualRuntime = Floor - WakeUpLead;
    }

    Threads.Add(thread);
  }

  void FairQueue::AddNew(Thread& thread) {
    thread.VirtualRuntime = Floor;

    Threads.Add(thread);
  }

  void FairQueue::AddYielding(Thread& thread) {
    const Thread* first = Threads.GetFirst();

    // With a large lead, the thread would come first again.
    if (first != nullptr && thread.VirtualRuntime < first->VirtualRuntime) {
      thread.VirtualRuntime = first->VirtualRuntime;
    }

    Threads.Add(thread);
  }

  void FairQueue::Remove(Thread& thread) {
    Threads.Remove(thread);
  }

  Thread* FairQueue::TakeFirst() {
    Thread* first = Threads.GetFirst();

    if (first != nullptr) {
      Remove(*first);
      RaiseFloor(first->VirtualRuntime);
    }

    return first;
  }

  void FairQueue::Charge(Thread& running, UInt32 time) {
    const Thread* first = Threads.GetFirst();
    UInt64 tickCost = GetTickCost(running.GetPriority());

    running.VirtualRuntime += tickCost * time / RunTimer::PartsPerTick;

    RaiseFloor(
      first != nullptr && first->VirtualRuntime < running.VirtualRuntime
        ? first->VirtualRuntime
        : running.VirtualRuntime
    );
  }

  void FairQueue::RaiseFloor(UInt64 runtime) {
    if (runtime > Floor) {
      Floor = runtime;
    }
  }
}

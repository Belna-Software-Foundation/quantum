/**
 * @file System/Kernel/Threads/RealTimeQueue.cpp
 * @brief Implements the queue of the ready threads in the real-time band.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Threads/RealTimeQueue.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The time slices by priority, in ticks, the lowest of the band
     *        first.
     */
    constexpr UInt8 TimeSlices[] = {
      6, 6, 5, 5, 5, 4, 4, 4, 4, 4, 3, 3, 3, 2, 1, 1
    };
  }

  UInt32 RealTimeQueue::GetTimeSlice(ThreadPriority priority) {
    static_assert(sizeof(TimeSlices) == LevelCount);

    return TimeSlices[GetLevel(priority)];
  }

  void RealTimeQueue::AddLast(Thread& thread) {
    Size level = GetLevel(thread.GetPriority());

    Levels[level].AddLast(thread);
    UsedLevels.Set(level);
  }

  void RealTimeQueue::AddFirst(Thread& thread) {
    Size level = GetLevel(thread.GetPriority());

    Levels[level].AddFirst(thread);
    UsedLevels.Set(level);
  }

  void RealTimeQueue::Remove(Thread& thread) {
    Size level = GetLevel(thread.GetPriority());

    Levels[level].Remove(thread);

    if (Levels[level].IsEmpty()) {
      UsedLevels.Clear(level);
    }
  }

  Thread* RealTimeQueue::TakeFirst() {
    Size level = UsedLevels.FindLast(LevelCount);

    if (level == LevelCount) {
      return nullptr;
    } else {
      Thread* first = Levels[level].GetFirst();

      Remove(*first);

      return first;
    }
  }

  Size RealTimeQueue::GetLevel(ThreadPriority priority) {
    return static_cast<Size>(priority) -
      static_cast<Size>(ThreadPriority::RealTime);
  }
}

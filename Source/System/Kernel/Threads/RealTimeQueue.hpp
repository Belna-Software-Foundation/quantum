/**
 * @file System/Kernel/Threads/RealTimeQueue.hpp
 * @brief Declares the queue of the ready threads in the real-time band.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Bitmap.hpp>
#include <LinkedList.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The threads with a real-time priority that are ready to run.
   * @details
   *   There is a list for each priority, and the first thread of the highest
   *   list that is not empty comes next. A bitmap with a bit for each list
   *   finds that list in one step, however many threads there are.
   *
   *   Takes no lock; its user does.
   */
  class RealTimeQueue {
    public:
      constexpr RealTimeQueue() = default;

      RealTimeQueue(const RealTimeQueue&) = delete;
      RealTimeQueue& operator=(const RealTimeQueue&) = delete;

      /**
       * @brief Returns how long a thread may run while others with the same
       *        priority are ready.
       * @param priority The priority, in the real-time band.
       * @return The time in ticks, which is shorter for higher priorities.
       */
      [[nodiscard]] static UInt32 GetTimeSlice(ThreadPriority priority);

      /**
       * @brief Tells whether no thread is ready.
       * @return `true` if the queue is empty.
       */
      [[nodiscard]] bool IsEmpty() const {
        return UsedLevels.FindLast(LevelCount) == LevelCount;
      }

      /**
       * @brief Adds a thread behind those with the same priority.
       * @param thread The thread, which must not be on any list.
       */
      void AddLast(Thread& thread);

      /**
       * @brief Adds a thread before those with the same priority.
       * @param thread The thread, which must not be on any list.
       */
      void AddFirst(Thread& thread);

      /**
       * @brief Takes a thread out of the queue, wherever it is.
       * @param thread The thread, which must be in the queue.
       */
      void Remove(Thread& thread);

      /**
       * @brief Takes the first thread with the highest priority.
       * @return The thread, or `nullptr` if none is ready.
       */
      [[nodiscard]] Thread* TakeFirst();

    private:
      /**
       * @brief The number of priorities in the band.
       */
      static constexpr Size LevelCount =
        ThreadPriorityCount - static_cast<Size>(ThreadPriority::RealTime);

      /**
       * @brief The words of @ref UsedLevels.
       */
      UInt32 UsedLevelWords[Bitmap::GetWordCount(LevelCount)] = {};

      /**
       * @brief Which of @ref Levels have threads.
       */
      Bitmap UsedLevels {UsedLevelWords};

      /**
       * @brief The threads by priority, the lowest of the band first.
       */
      LinkedList<Thread> Levels[LevelCount];

      /**
       * @brief Returns where the threads of a priority are.
       * @param priority The priority, in the real-time band.
       * @return Its index in @ref Levels.
       */
      [[nodiscard]] static Size GetLevel(ThreadPriority priority);
  };
}

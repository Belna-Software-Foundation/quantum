/**
 * @file System/Kernel/Threads/ReadyQueue.hpp
 * @brief Declares the queue of all threads that are ready to run, which decides
 *        which one comes next and for how long.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Threads/FairQueue.hpp>
#include <Threads/RealTimeQueue.hpp>
#include <Threads/RunTimer.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The threads that are ready to run, and the rules for which one comes
   *        next and how long it may run.
   * @details
   *   Joins two ways to schedule, one for each band of @ref ThreadPriority. The
   *   threads of the real-time band, in a @ref RealTimeQueue, always come
   *   first, and strictly by priority. The time-sharing band, in a
   *   @ref FairQueue, shares the time they leave.
   *
   *   A thread's turn lasts until it waits or yields, or until its time slice
   *   is used up. If a more urgent thread interrupts the turn, the thread gets
   *   the rest of it later.
   *
   *   Only decides; the @ref Scheduler switches the threads. Takes no lock; its
   *   user does.
   */
  class ReadyQueue {
    public:
      constexpr ReadyQueue() = default;

      ReadyQueue(const ReadyQueue&) = delete;
      ReadyQueue& operator=(const ReadyQueue&) = delete;

      /**
       * @brief Tells whether a thread that became ready takes the processor
       *        from the running one, rather than wait until the turn is over.
       * @param ready The thread that became ready.
       * @param running The running thread.
       * @return
       *   `true` if `ready` is in the real-time band and has the higher
       *   priority, or if both are in the time-sharing band and `ready` has
       *   used clearly less; see @ref FairQueue::IsFarBehind.
       */
      [[nodiscard]] static bool IsMoreUrgent(
        const Thread& ready,
        const Thread& running
      );

      /**
       * @brief Tells whether no thread is ready.
       * @return `true` if the queue is empty.
       */
      [[nodiscard]] bool IsEmpty() const {
        return RealTimeThreads.IsEmpty() && FairThreads.IsEmpty();
      }

      /**
       * @brief Adds a thread that has never run.
       * @param thread The thread.
       */
      void AddNew(Thread& thread);

      /**
       * @brief Adds a thread that has waited for something.
       * @param thread The thread, which must not be in the queue.
       */
      void AddWoken(Thread& thread);

      /**
       * @brief Adds a thread that gave up the processor to let others run.
       * @param thread The thread, which must not be in the queue.
       */
      void AddYielding(Thread& thread);

      /**
       * @brief Adds the running thread after an interrupt.
       * @details If its turn is not over, it keeps the rest of its time slice
       *          and, in the real-time band, comes before the threads with the
       *          same priority.
       * @param thread The thread, which must not be in the queue.
       */
      void AddInterrupted(Thread& thread);

      /**
       * @brief Takes the thread that should run next.
       * @return The thread, or `nullptr` if none is ready.
       */
      [[nodiscard]] Thread* TakeNext();

      /**
       * @brief Counts time of the processor against the running thread.
       * @param running The thread, which must not be in the queue.
       * @param time The time it has run, in parts of a tick; see
       *             @ref RunTimer::PartsPerTick.
       */
      void CountTime(Thread& running, UInt32 time);

      /**
       * @brief Changes how important a thread is now.
       * @details If it is ready, it moves to where threads with the new
       *          priority wait.
       * @param thread The thread, in the queue or not.
       * @param priority The new priority.
       */
      void SetPriority(Thread& thread, ThreadPriority priority);

      /**
       * @brief Tells whether the running thread has used up its time slice, to
       *        the nearest tick.
       * @details The time slice gets shorter when more threads become ready.
       * @param running The thread, which must not be in the queue.
       * @return `true` if another thread should have a turn.
       */
      [[nodiscard]] bool IsTurnOver(const Thread& running) const;

    private:
      /**
       * @brief The ready threads of the real-time band.
       */
      RealTimeQueue RealTimeThreads;

      /**
       * @brief The ready threads of the time-sharing band.
       */
      FairQueue FairThreads;

      /**
       * @brief The longest time that is counted for a turn, in parts of a tick.
       * @details No time slice is longer, so there is no need to count on.
       */
      static constexpr UInt32 MaximumTimeUsed =
        FairQueue::TargetLatency * RunTimer::PartsPerTick;
  };
}

/**
 * @file System/Kernel/Threads/FairQueue.hpp
 * @brief Declares the queue of the ready threads in the time-sharing band.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <BalancedTree.hpp>
#include <Threads/Thread.hpp>
#include <Threads/ThreadPriority.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief The threads of the time-sharing band that are ready to run, which
   *        get the processor in proportion to their priorities.
   * @details
   *   Each thread has a virtual runtime: the time it has used the processor,
   *   which counts for less the higher its priority is. The thread with the
   *   lowest one always comes next. So they all grow side by side, which means
   *   that a thread whose time counts for half as much gets twice as much of
   *   it. This way to share is known as completely fair scheduling (CFS).
   *
   *   The threads are in a @ref BalancedTree, sorted by virtual runtime, so
   *   adding one and finding the next one stay fast however many there are.
   *
   *   A thread that waits for something does not use the processor, and would
   *   come back with a virtual runtime far below the others. It could then keep
   *   the processor until it has caught up. So there is a floor, the lowest
   *   virtual runtime of the threads that are ready or running, and a thread
   *   that comes back is moved up to just below it.
   *
   *   Since it comes back below the others, it usually takes the processor from
   *   the running one. That is what makes a program answer quickly while others
   *   are busy, and it costs them nothing in the long run.
   *
   *   Takes no lock; its user does.
   */
  class FairQueue {
    public:
      /**
       * @brief The time in which every ready thread should get a turn, in
       *        ticks.
       * @details They share it, so the more there are, the shorter each turn
       *          is. Also the longest turn there is.
       */
      static constexpr UInt32 TargetLatency = 48;

      /**
       * @brief The shortest turn, in ticks, however many threads are ready.
       * @details With more than 24 of them, @ref TargetLatency is therefore
       *          exceeded. Shorter turns would spend too much of the time on
       *          switching.
       */
      static constexpr UInt32 MinimumTimeSlice = 2;

      /**
       * @brief Returns how long the running thread may run while others are
       *        ready.
       * @return Its part of @ref TargetLatency, in ticks. The running thread is
       *         not in the queue, but counts.
       */
      [[nodiscard]] UInt32 GetTimeSlice() const;

      /**
       * @brief Tells whether a thread that became ready has used so much less
       *        than the running one that it should not wait for its turn.
       * @details
       *   It has to be behind by at least a tick of its own. Otherwise, threads
       *   that wake often would cause more switches than they are worth. A tick
       *   counts for much with a low priority, so threads in the background
       *   rarely interrupt others.
       * @param ready The thread that became ready.
       * @param running The running thread.
       * @return `true` if `ready` should run now.
       */
      [[nodiscard]] static bool IsFarBehind(
        const Thread& ready,
        const Thread& running
      );

      /**
       * @brief Tells whether no thread is ready.
       * @return `true` if the queue is empty.
       */
      [[nodiscard]] bool IsEmpty() const {
        return Threads.IsEmpty();
      }

      /**
       * @brief Adds a thread that has run before.
       * @details
       *   If it has waited for something, it comes before the threads that were
       *   busy meanwhile, but only with a small lead. Threads that wait a lot,
       *   which are often those that someone is looking at, thus get their turn
       *   soon.
       * @param thread The thread, which must not be in the queue.
       */
      void Add(Thread& thread);

      /**
       * @brief Adds a thread that has never run.
       * @details It starts level with the thread that has used the least, so it
       *          neither waits for the others to use as much as they have
       *          already, nor has anything to catch up on.
       * @param thread The thread.
       */
      void AddNew(Thread& thread);

      /**
       * @brief Adds a thread that gave up the processor to let others run.
       * @details It comes behind at least one of the others, if there are any.
       * @param thread The thread, which must not be in the queue.
       */
      void AddYielding(Thread& thread);

      /**
       * @brief Takes a thread out of the queue, wherever it is.
       * @param thread The thread, which must be in the queue.
       */
      void Remove(Thread& thread);

      /**
       * @brief Takes the thread with the lowest virtual runtime. Among equals,
       *        the one that was added first.
       * @return The thread, or `nullptr` if none is ready.
       */
      [[nodiscard]] Thread* TakeFirst();

      /**
       * @brief Counts time of the processor against a thread.
       * @param running The running thread, which must not be in the queue.
       * @param time The time it has run, in parts of a tick; see
       *             @ref RunTimer::PartsPerTick.
       */
      void Charge(Thread& running, UInt32 time);

    private:
      /**
       * @brief The ready threads, the one with the lowest virtual runtime
       *        first.
       */
      BalancedTree<Thread> Threads;

      /**
       * @brief The lowest virtual runtime of the ready threads and the running
       *        one. Never goes down.
       */
      UInt64 Floor = 0;

      /**
       * @brief Moves @ref Floor up to a virtual runtime, if that is higher.
       * @param runtime The virtual runtime.
       */
      void RaiseFloor(UInt64 runtime);
  };
}

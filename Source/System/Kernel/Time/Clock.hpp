/**
 * @file System/Kernel/Time/Clock.hpp
 * @brief Declares the clock that counts timer ticks and turns them into time.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <LinkedList.hpp>
#include <Sync/Spinlock.hpp>
#include <Threads/WaitQueue.hpp>
#include <Time/ITickListener.hpp>
#include <Time/TimerDevice.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Counts timer ticks since the timer started.
   * @details
   *   A @ref TimerDevice tells the clock about each tick. The count is 64
   *   bits, so it does not wrap in any uptime that matters, and is read and
   *   updated atomically, so a tick from an interrupt never tears a read.
   *
   *   Threads that sleep are kept in the order they wake, so a tick only looks
   *   at the first of them.
   */
  class Clock final : public ITickListener {
    public:
      /**
       * @brief The ticks per second the timer is started at.
       */
      static constexpr UInt32 TickFrequency = 1000;

      static_assert(
        1000 % TickFrequency == 0,
        "GetMilliseconds() needs a whole number of milliseconds per tick"
      );

      /**
       * @brief Starts a timer at @ref TickFrequency, with this clock counting
       *        its ticks.
       * @details
       *   Call once, after @ref KernelInterrupts has started. Ticks arrive
       *   once interrupts are enabled. Panics if the timer does not start.
       * @param timer The timer.
       */
      void Start(TimerDevice& timer);

      /**
       * @brief Counts a tick of the timer, here and against the running
       *        thread.
       */
      void HandleTick() override;

      /**
       * @brief Counts one tick, and wakes the threads whose time has come.
       */
      void Tick();

      /**
       * @brief Returns the ticks counted so far.
       * @return The count.
       */
      [[nodiscard]] UInt64 GetTicks() const;

      /**
       * @brief Returns the time since the timer started.
       * @return The time, in milliseconds.
       */
      [[nodiscard]] UInt64 GetMilliseconds() const;

      /**
       * @brief Stops the calling thread for at least a number of milliseconds.
       * @details
       *   Other threads run meanwhile. The thread is ready again when the time
       *   is up. It then runs at once if it is more urgent than the running
       *   thread; see @ref ReadyQueue::IsMoreUrgent. Otherwise it waits for its
       *   turn, which usually comes within @ref FairQueue::TargetLatency ticks.
       *   Panics if interrupts are disabled, or if the scheduler has not
       *   started.
       * @param milliseconds How long to wait.
       */
      void Sleep(UInt64 milliseconds);

    private:
      /**
       * @brief A thread in @ref Sleep. It is on that thread's stack.
       */
      struct Sleeper {
          /**
           * @brief Creates the record of a sleeping thread.
           * @param lock The clock's lock.
           * @param wakeTime The time to wake at, in milliseconds.
           */
          Sleeper(Spinlock& lock, UInt64 wakeTime)
            : WakeTime(wakeTime), Queue(lock) {}

          /**
           * @brief The next sleeper on the list, which wakes later.
           */
          Sleeper* Next = nullptr;

          /**
           * @brief The previous sleeper on the list, which wakes earlier.
           */
          Sleeper* Previous = nullptr;

          /**
           * @brief When to wake, in milliseconds since the timer started.
           */
          UInt64 WakeTime;

          /**
           * @brief Whether the time has come.
           */
          bool IsDue = false;

          /**
           * @brief Where the thread waits.
           */
          WaitQueue Queue;
      };

      /**
       * @brief The ticks counted so far.
       * @details 8-byte aligned, so 32-bit x86 can update it atomically.
       */
      alignas(8) UInt64 Ticks = 0;

      /**
       * @brief Guards @ref Sleepers, and is held while a tick is counted.
       */
      Spinlock Lock;

      /**
       * @brief The sleeping threads, the first one to wake first.
       */
      LinkedList<Sleeper> Sleepers;

      /**
       * @brief Puts a sleeper on the list, behind those that wake no later.
       * @details @ref Lock must be held.
       * @param sleeper The sleeper.
       */
      void AddSleeper(Sleeper& sleeper);
  };

  /**
   * @brief The kernel's clock, driven by the machine's timer once started.
   * @details Constant initialized: no constructor runs for globals.
   */
  extern Clock KernelClock;
}

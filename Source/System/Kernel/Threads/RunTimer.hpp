/**
 * @file System/Kernel/Threads/RunTimer.hpp
 * @brief Declares the timer that measures how long threads run.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief Measures how long threads run, more finely than in clock ticks.
   * @details
   *   Many threads run for less than a tick before they wait again. If only
   *   ticks counted, those that happen to run between two of them would use the
   *   processor for free. So the time comes from the processor's cycle counter.
   *
   *   How long a cycle takes differs between processors. The timer finds out by
   *   counting the cycles from tick to tick, and gives times in parts of a
   *   tick.
   *
   *   Each processor needs its own, which is used with interrupts disabled.
   */
  class RunTimer {
    public:
      /**
       * @brief The unit of the times: a tick has this many parts.
       */
      static constexpr UInt32 PartsPerTick = 1024;

      /**
       * @brief Starts to measure. Call once, before anything else here.
       */
      void Start();

      /**
       * @brief Takes note of a clock tick, to know how long ticks are.
       */
      void HandleTick();

      /**
       * @brief Ends the time being measured, and starts the next one.
       * @return
       *   The time since the last call, in parts of a tick. Rounded up, so no
       *   time is free, however short. 0 before the first tick, when the length
       *   of a tick is not known.
       */
      [[nodiscard]] UInt32 Restart();

    private:
      /**
       * @brief How many ticks the average length is taken over, roughly.
       * @details One tick alone may come late, if interrupts were disabled.
       */
      static constexpr UInt32 MaximumSampleCount = 16;

      /**
       * @brief The cycle counter when the time being measured started.
       */
      UInt64 StartCycle = 0;

      /**
       * @brief The cycle counter at the last tick.
       */
      UInt64 LastTickCycle = 0;

      /**
       * @brief The average length of a tick, in cycles, or 0 before the first.
       */
      UInt32 TickLength = 0;

      /**
       * @brief The ticks measured so far, at most @ref MaximumSampleCount.
       */
      UInt32 SampleCount = 0;

      /**
       * @brief Reads the cycle counter and returns how far it has come.
       * @param since An earlier value, which is replaced by the new one.
       * @return The cycles between the two, or the largest @ref UInt32 if there
       *         are more.
       */
      [[nodiscard]] static UInt32 CountCycles(UInt64& since);
  };
}

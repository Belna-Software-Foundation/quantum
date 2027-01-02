/**
 * @file System/Kernel/Threads/ThreadPriority.hpp
 * @brief Defines how important a thread is to the scheduler.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  /**
   * @brief How important a thread is, from 0 to 31.
   * @details
   *   There are two bands. A thread in the real-time band, from
   *   @ref ThreadPriority::RealTime on, runs before every thread with a lower
   *   priority, for as long as it has work. It is for threads that do little at
   *   a time but must do it right away. One that never waits leaves nothing for
   *   the rest.
   *
   *   The threads below that, in the time-sharing band, share what is left of
   *   the processor. A higher priority gives a larger share there, and every
   *   thread gets some.
   *
   *   The names are only the priorities in use. Those in between are valid too,
   *   with a cast.
   */
  enum class ThreadPriority : UInt8 {
    /**
     * @brief For work that can always wait. Gets almost nothing while other
     *        threads are busy.
     */
    Idle = 0,

    /**
     * @brief The lowest priority for ordinary work.
     */
    Lowest = 1,

    /**
     * @brief For work that matters less than most.
     */
    Low = 5,

    /**
     * @brief What threads have unless they ask for something else.
     */
    Normal = 10,

    /**
     * @brief The highest priority of the time-sharing band.
     */
    High = 15,

    /**
     * @brief The lowest priority of the real-time band.
     */
    RealTime = 16,

    /**
     * @brief For threads that react to what someone types.
     */
    Input = 22,

    /**
     * @brief The highest priority there is, for what the system can't go on
     *        without.
     */
    Critical = 31
  };

  /**
   * @brief The number of priorities.
   */
  inline constexpr Size ThreadPriorityCount = 32;

  /**
   * @brief Tells whether a priority is in the real-time band.
   * @param priority The priority.
   * @return `true` if it is, `false` if it is in the time-sharing band.
   */
  [[nodiscard]] constexpr bool IsRealTime(ThreadPriority priority) {
    return priority >= ThreadPriority::RealTime;
  }
}

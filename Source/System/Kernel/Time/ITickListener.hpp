/**
 * @file System/Kernel/Time/ITickListener.hpp
 * @brief Declares the interface of code that a timer calls.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Something that a @ref TimerDevice tells about its ticks.
   * @details Never destroyed through this interface, so its destructor is
   *          protected rather than virtual.
   */
  class ITickListener {
    public:
      /**
       * @brief Handles one tick of the timer.
       * @details Runs in an interrupt handler, so the rules of
       *          @ref IInterruptHandler::HandleInterrupt apply.
       */
      virtual void HandleTick() = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~ITickListener() = default;
  };
}

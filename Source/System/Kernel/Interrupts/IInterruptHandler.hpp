/**
 * @file System/Kernel/Interrupts/IInterruptHandler.hpp
 * @brief Defines the interface of an object that handles the interrupts of an
 *        interrupt line.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief Something that handles the interrupts of an interrupt line, such as
   *        the driver of the device on that line.
   * @details
   *   Pass a handler to @ref InterruptDispatcher::SetHandler to have it called
   *   for a line's interrupts.
   *
   *   A handler has to outlive its time in the dispatcher, and is never
   *   destroyed through this interface, so its destructor is protected rather
   *   than virtual.
   */
  class IInterruptHandler {
    public:
      /**
       * @brief Handles one interrupt on the handler's line.
       * @details
       *   Runs with interrupts disabled, in the middle of whatever the
       *   processor was doing, so it must be short and must not sleep. Data it
       *   shares with other code must be changed atomically, or by that code
       *   only with interrupts disabled.
       */
      virtual void HandleInterrupt() = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~IInterruptHandler() = default;
  };
}

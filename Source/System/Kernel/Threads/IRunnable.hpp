/**
 * @file System/Kernel/Threads/IRunnable.hpp
 * @brief Defines the interface of the work a thread does.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

namespace Kernel {
  /**
   * @brief A piece of work that a @ref Thread runs.
   * @details
   *   The object also holds whatever the work needs, so a thread takes no
   *   arguments. It has to outlive the thread that runs it, and is never
   *   destroyed through this interface, so its destructor is protected rather
   *   than virtual.
   */
  class IRunnable {
    public:
      /**
       * @brief Does the work. The thread is finished when this returns.
       * @details Runs on the thread's own stack, with interrupts enabled. It
       *          must return with interrupts enabled too.
       */
      virtual void Run() = 0;

    protected:
      /**
       * @brief Does nothing; only a derived class can be destroyed.
       */
      ~IRunnable() = default;
  };
}

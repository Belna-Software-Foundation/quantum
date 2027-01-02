/**
 * @file System/Kernel/CPU/PerCPU.hpp
 * @brief Defines per-processor kernel data.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Types.hpp>

namespace Kernel {
  class Thread;

  /**
   * @brief Per-CPU arrays are sized for this many processors.
   */
  inline constexpr UInt32 MaximumCPUCount = 32;

  /**
   * @brief Data owned by one processor.
   * @details Grows as subsystems add per-CPU state.
   */
  struct PerCPU {
      /**
       * @brief This processor's index in per-CPU arrays.
       */
      UInt32 Index = 0;

      /**
       * @brief The thread this processor is running, or `nullptr` if it runs
       *        no threads. Read it with @ref Thread::GetCurrent.
       */
      Thread* CurrentThread = nullptr;

      /**
       * @brief Whether the running thread should make way for another one as
       *        soon as it can; see @ref Scheduler::SwitchIfRequested.
       */
      bool SwitchRequested = false;
  };
}

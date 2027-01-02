/**
 * @file System/Kernel/Testing/Host/Fakes/FakeCPU.hpp
 * @brief Declares the test controls for the host fake of the processor.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <functional>

#include <Types.hpp>

namespace Kernel::Testing {
  /**
   * @brief Sets what the calling fake processor does each time it waits for an
   *        interrupt, in place of the interrupt.
   * @param action The action, or an empty function to only give up the host
   *               processor again.
   */
  void SetFakeWaitAction(std::function<void()> action);

  /**
   * @brief Lets time pass on the calling fake processor, whose cycle counter
   *        otherwise stands still.
   * @param cycles The number of clock cycles.
   */
  void AdvanceFakeCycles(UInt64 cycles);
}

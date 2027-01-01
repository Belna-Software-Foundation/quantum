/**
 * @file System/Kernel/Arch/x86/CurrentCPU.hpp
 * @brief Declares access to the calling processor's @ref Kernel::PerCPU data.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <CPU/PerCPU.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Returns the calling processor's data.
   * @details With interrupts enabled, the calling thread can be switched out
   *          and later continue on another processor. Disable them while using
   *          data that must be this processor's.
   * @return The calling processor's @ref PerCPU.
   */
  [[nodiscard]] PerCPU& GetCurrentCPU();
}

/**
 * @file System/Kernel/Arch/x86/CurrentCpu.cpp
 * @brief Access to the calling processor's `PerCpu` data.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CurrentCpu.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The boot processor's data.
     * @details One processor until SMP bring-up exists.
     */
    PerCpu KBootCpu;
  }

  PerCpu& GetCurrentCpu() {
    return KBootCpu;
  }
}

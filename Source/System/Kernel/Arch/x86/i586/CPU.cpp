/**
 * @file System/Kernel/Arch/x86/i586/CPU.cpp
 * @brief Implements the i586-specific processor primitives.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/CPU.hpp>
#include <Arch/x86/i586/DescriptorTables.hpp>
#include <Arch/x86/i586/Interrupts/Exceptions.hpp>
#include <Base/Debug.hpp>
#include <Base/Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The interrupt enable flag (`IF`) in `EFLAGS`.
     */
    constexpr UInt32 FlagsInterruptEnable = 1 << 9;
  }

  void InitializeCPU() {
    InitializeDescriptorTables();

    if constexpr (IsDebugBuild) {
      CheckExceptions();
    }
  }

  bool AreInterruptsEnabled() {
    UInt32 flags;

    asm volatile("pushfd\n\tpop %0" : "=r"(flags) : : "memory");

    return (flags & FlagsInterruptEnable) != 0;
  }
}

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
#include <Debug.hpp>
#include <Panic.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The interrupt enable flag (`IF`) in `EFLAGS`.
     */
    constexpr UInt32 FlagsInterruptEnable = 1 << 9;

    /**
     * @brief The emulation flag (`EM`) in `CR0`: floating-point instructions
     *        raise an exception.
     */
    constexpr UInt32 ControlRegister0Emulation = 1 << 2;

    /**
     * @brief The number of the `CPUID` query for the processor's features.
     */
    constexpr UInt32 FeatureQuery = 1;

    /**
     * @brief The feature flag (`TSC`) of processors that count their cycles.
     */
    constexpr UInt32 FeatureCycleCounter = 1 << 4;

    /**
     * @brief Panics if the processor does not count its cycles, which the
     *        scheduler needs.
     */
    void RequireCycleCounter() {
      UInt32 query = FeatureQuery;
      UInt32 features;

      asm volatile("cpuid" : "+a"(query), "=d"(features) : : "ebx", "ecx");

      if ((features & FeatureCycleCounter) == 0) {
        Panic("CPU: the processor has no cycle counter");
      }
    }

    /**
     * @brief Makes floating-point instructions raise an exception.
     * @details A thread switch does not save the floating-point registers, so
     *          programs that used them would change each other's.
     */
    void DisableFloatingPoint() {
      UInt32 value;

      asm volatile("mov %0, cr0" : "=r"(value));

      value |= ControlRegister0Emulation;

      asm volatile("mov cr0, %0" : : "r"(value));
    }
  }

  void InitializeCPU() {
    InitializeDescriptorTables();
    RequireCycleCounter();
    DisableFloatingPoint();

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

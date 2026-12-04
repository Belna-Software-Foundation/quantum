/**
 * @file System/Kernel/Arch/x86/i586/Memory/PhysicalMemory.cpp
 * @brief Core physical memory management functions for the i586 architecture.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Layout.hpp>
#include <Arch/x86/PhysicalMemory.hpp>

namespace Kernel::Arch::x86 {
  // The direct map starts at the kernel's virtual base: physical 0 is mapped
  // at KernelVirtualBase.

  VirtualAddress PhysicalMemory::ToVirtual(PhysicalAddress address) {
    return VirtualAddress(address.GetValue() + KernelVirtualBase.GetValue());
  }

  PhysicalAddress PhysicalMemory::ToPhysical(VirtualAddress address) {
    return PhysicalAddress(address.GetValue() - KernelVirtualBase.GetValue());
  }

  PageFrameNumber PhysicalMemory::GetDirectMapEnd() {
    return PageFrameNumber(DirectMapSize >> PageShift);
  }

  PageFrameNumber PhysicalMemory::GetAddressableEnd() {
    return AddressableEnd;
  }
}

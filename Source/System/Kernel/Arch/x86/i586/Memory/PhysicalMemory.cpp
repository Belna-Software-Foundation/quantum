/**
 * @file System/Kernel/Arch/x86/i586/Memory/PhysicalMemory.cpp
 * @brief Implements the i586 direct map: physical memory below 768 MiB at 3
 *        GiB.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Layout.hpp>
#include <Arch/x86/i586/Memory/PageDirectory.hpp>
#include <Arch/x86/Paging.hpp>
#include <Arch/x86/PhysicalMemory.hpp>

namespace Kernel::Arch::x86 {
  // The direct map starts at the kernel's virtual base: physical 0 is mapped
  // at KernelVirtualBase.

  static_assert(DirectMapSize % LargePageSize == 0);
  static_assert(BootDirectMapSize <= DirectMapSize);

  void PhysicalMemory::InitializeDirectMap() {
    PageTableEntry* directory = GetKernelPageDirectory();
    Size first = DirectoryIndexOf(KernelVirtualBase);

    // Large pages need no page tables, so this allocates nothing.
    for (Size index = 0; index < DirectMapSize / LargePageSize; ++index) {
      directory[first + index] =
        (index << LargePageShift) | PageLarge | PageWritable | PagePresent;
    }

    LoadPageDirectory(GetKernelPageDirectoryAddress());
  }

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

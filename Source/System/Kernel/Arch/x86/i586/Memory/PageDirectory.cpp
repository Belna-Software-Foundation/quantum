/**
 * @file System/Kernel/Arch/x86/i586/Memory/PageDirectory.cpp
 * @brief Implements access to the kernel's page directory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Memory/PageDirectory.hpp>
#include <Arch/x86/PhysicalMemory.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    /**
     * @brief The kernel's page directory.
     * @details In `.bss`, so it starts zeroed. It is part of the kernel image,
     *          which the direct map covers.
     */
    alignas(PageSize) PageTableEntry KernelPageDirectory[EntriesPerTable];
  }

  PageTableEntry* GetKernelPageDirectory() {
    return KernelPageDirectory;
  }

  PhysicalAddress GetKernelPageDirectoryAddress() {
    return PhysicalMemory::ToPhysical(
      VirtualAddress::FromPointer(KernelPageDirectory)
    );
  }
}

/**
 * @file System/Kernel/Arch/x86/i586/Memory/PageDirectory.cpp
 * @brief Implements the kernel's page directory.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Memory/PageDirectory.hpp>

namespace Kernel::Arch::x86 {
  alignas(PageSize) PageTableEntry KernelPageDirectory[EntriesPerTable];
}

/**
 * @file System/Kernel/Arch/x86/Memory/Paging.hpp
 * @brief Implements x86 paging control: loading a page directory and flushing
 *        the TLB.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Macros.hpp>
#include <Memory/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Makes a page directory the current one by loading it into `CR3`.
   * @details Also flushes every TLB entry on this processor.
   * @param directory The physical address of the page directory.
   */
  Q_ALWAYS_INLINE void LoadPageDirectory(PhysicalAddress directory) {
    asm volatile("mov cr3, %0" : : "r"(directory.GetValue()) : "memory");
  }

  /**
   * @brief Returns the current page directory, from `CR3`.
   * @return The physical address of the page directory.
   */
  [[nodiscard]] Q_ALWAYS_INLINE PhysicalAddress GetPageDirectory() {
    UIntPtr directory;

    asm volatile("mov %0, cr3" : "=r"(directory));

    return PhysicalAddress(directory);
  }

  /**
   * @brief Flushes this processor's TLB entry for one page, with `INVLPG`.
   * @details Needed after a present page table entry changes. Other
   *          processors keep their own entries.
   * @param address Any address in the page.
   */
  Q_ALWAYS_INLINE void InvalidatePage(VirtualAddress address) {
    asm volatile("invlpg [%0]" : : "r"(address.GetValue()) : "memory");
  }
}

/**
 * @file System/Kernel/Arch/x86/i586/Memory/PageDirectory.hpp
 * @brief
 *   Defines i586 page table entries and declares access to the kernel's page
 *   directory.
 * @details
 *   i586 pages with two levels and 32-bit entries, without PAE: a page
 *   directory of 1024 entries, each mapping 4 MiB either with one large page or
 *   through a page table of 1024 entries of 4 KiB pages. i586-internal.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief An entry of a page directory or of a page table.
   */
  using PageTableEntry = UInt32;

  /**
   * @brief The number of entries in a page directory or a page table.
   */
  inline constexpr Size EntriesPerTable = 1024;

  /**
   * @brief log2 of @ref LargePageSize.
   */
  inline constexpr Size LargePageShift = 22;

  /**
   * @brief The size of the memory one page directory entry maps (4 MiB).
   */
  inline constexpr Size LargePageSize = Size(1) << LargePageShift;

  /**
   * @brief The entry maps something.
   */
  inline constexpr PageTableEntry PagePresent = 1 << 0;

  /**
   * @brief Writes are allowed.
   */
  inline constexpr PageTableEntry PageWritable = 1 << 1;

  /**
   * @brief Writes go straight to memory.
   */
  inline constexpr PageTableEntry PageWriteThrough = 1 << 3;

  /**
   * @brief The processor does not cache the memory.
   */
  inline constexpr PageTableEntry PageCacheDisabled = 1 << 4;

  /**
   * @brief A page directory entry maps one large page instead of pointing to
   *        a page table. Needs `CR4.PSE`, which `Entry.asm` sets.
   */
  inline constexpr PageTableEntry PageLarge = 1 << 7;

  /**
   * @brief The bits of an entry that hold a page-aligned physical address.
   */
  inline constexpr PageTableEntry PageAddressMask =
    ~PageTableEntry(PageSize - 1);

  /**
   * @brief Returns the page directory index that maps an address.
   * @param address The address.
   * @return The index of its page directory entry.
   */
  [[nodiscard]] constexpr Size DirectoryIndexOf(VirtualAddress address) {
    return address.GetValue() >> LargePageShift;
  }

  /**
   * @brief Returns the page table index that maps an address.
   * @param address The address.
   * @return The index of its entry in its page table.
   */
  [[nodiscard]] constexpr Size TableIndexOf(VirtualAddress address) {
    return (address.GetValue() >> PageShift) & (EntriesPerTable - 1);
  }

  /**
   * @brief Returns the kernel's page directory.
   * @details Empty until @ref PhysicalMemory::InitializeDirectMap fills it and
   *          makes it current.
   * @return Its first entry.
   */
  [[nodiscard]] PageTableEntry* GetKernelPageDirectory();

  /**
   * @brief Returns the physical address of the kernel's page directory.
   * @return The address to load into `CR3`.
   */
  [[nodiscard]] PhysicalAddress GetKernelPageDirectoryAddress();
}

/**
 * @file System/Kernel/Arch/x86/i586/Memory/Layout.hpp
 * @brief Defines the i586 kernel's address space layout.
 * @details
 *   The kernel owns the top 1 GiB of every address space. Its first 768 MiB is
 *   the direct map of physical memory; the rest is left for mappings the kernel
 *   makes itself (temporary mappings of HighMem, page tables).
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright
 *   Copyright 2026 Belna Software Foundation.
 *   Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Where the kernel image is loaded in physical memory (1 MiB).
   * @details Must match `i586/Kernel.ld` and `i586/Entry.asm`.
   */
  inline constexpr PhysicalAddress KernelPhysicalBase { 0x0010'0000 };

  /**
   * @brief Start of the kernel's top 1 GiB of every address space (3 GiB).
   * @details Physical 0 is mapped here: the direct map starts at this address.
   *          Must match `i586/Kernel.ld` and `i586/Entry.asm`.
   */
  inline constexpr VirtualAddress KernelVirtualBase { 0xC000'0000 };

  /**
   * @brief The start of the user area, the range of a @ref UserPageTable
   *        (4 MiB).
   * @details Nothing is ever mapped below it, so that a null pointer faults
   *          even with a large offset added.
   */
  inline constexpr VirtualAddress UserAreaStart { 0x0040'0000 };

  /**
   * @brief The end of the user area: everything below the kernel's part.
   */
  inline constexpr VirtualAddress UserAreaEnd = KernelVirtualBase;

  /**
   * @brief The size of the direct map of physical memory (768 MiB).
   */
  inline constexpr Size DirectMapSize = 768 * 1024 * 1024;

  /**
   * @brief How much of physical memory the boot page tables map (16 MiB).
   * @details `Entry.asm` maps it both at `0` and at @ref KernelVirtualBase
   *          until @ref PhysicalMemory::InitializeDirectMap replaces those
   *          tables. Must match `i586/Entry.asm`.
   */
  inline constexpr Size BootDirectMapSize = 16 * 1024 * 1024;

  /**
   * @brief The start of the mapping area, the range of
   *        @ref KernelPageTable, just past the direct map (3.75 GiB).
   */
  inline constexpr VirtualAddress MappingAreaStart { 0xF000'0000 };

  /**
   * @brief The end of the mapping area.
   * @details The top 4 MiB of the address space stays unused, so the end is
   *          representable and one page directory entry is left free.
   */
  inline constexpr VirtualAddress MappingAreaEnd { 0xFFC0'0000 };

  /**
   * @brief The first frame the processor cannot address.
   * @details Without PAE, physical addresses are 32 bits: 4 GiB of frames.
   */
  inline constexpr PageFrameNumber AddressableEnd { 0x10'0000 };
}

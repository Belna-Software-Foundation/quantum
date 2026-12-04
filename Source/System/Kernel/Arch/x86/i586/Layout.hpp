/**
 * @file System/Kernel/Arch/x86/i586/Layout.hpp
 * @brief The i586 kernel's address space layout.
 * @details The kernel owns the top 1 GiB of every address space. Its first 768
 *          MiB is the direct map of physical memory; the rest is left for
 *          mappings the kernel makes itself (temporary mappings of HighMem,
 *          page tables).
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>

namespace Kernel::Arch::x86 {
  /**
   * @brief Where the kernel image is loaded in physical memory (1 MiB).
   * @details Must match `i586/Kernel.ld` and `i586/Entry.asm`.
   */
  inline constexpr PhysicalAddress KernelPhysicalBase {0x0010'0000};

  /**
   * @brief Start of the kernel's top 1 GiB of every address space (3 GiB).
   * @details Physical 0 is mapped here: the direct map starts at this address.
   *          Must match `i586/Kernel.ld` and `i586/Entry.asm`.
   */
  inline constexpr VirtualAddress KernelVirtualBase {0xC000'0000};

  /** @brief The size of the direct map of physical memory (768 MiB). */
  inline constexpr Size DirectMapSize = 768 * 1024 * 1024;

  /**
   * @brief The first frame the processor cannot address.
   * @details Without PAE, physical addresses are 32 bits: 4 GiB of frames.
   */
  inline constexpr PageFrameNumber AddressableEnd {0x10'0000};
}

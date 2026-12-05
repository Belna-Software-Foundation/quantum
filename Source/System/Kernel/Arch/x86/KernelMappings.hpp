/**
 * @file System/Kernel/Arch/x86/KernelMappings.hpp
 * @brief Single-page mappings in the kernel's mapping area.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Types.hpp>
#include <Result.hpp>

namespace Kernel {
  class PageAllocator;
}

namespace Kernel::Arch::x86 {
  /** @brief How `KernelMappings::Map()` maps a page. */
  struct KernelMappingOptions {
      /** @brief Whether the kernel may write to the page. */
      bool Writable = true;

      /**
       * @brief Whether the processor bypasses its caches for the page, as
       *        device memory needs.
       */
      bool Uncached = false;
  };

  /**
   * @brief Maps single pages into the kernel's mapping area, the part of the
   *        kernel's address space above the direct map.
   * @details For memory the direct map does not reach, such as HighMem frames
   *          and device memory. `Initialize()` allocates the page tables for
   *          the whole area once, so mapping never allocates and the kernel's
   *          page directory entries never change afterwards; every address
   *          space can share them. Callers choose the addresses they use in
   *          the area; nothing here hands them out.
   * @warning Unmapping flushes only this processor's TLB. Once other
   *          processors run, they must be told to flush too.
   */
  class KernelMappings {
    public:
      /**
       * @brief Allocates and installs the page tables for the whole area.
       * @details Call once, after the page allocator is initialized. Panics if
       *          it runs out of memory.
       * @param allocator The allocator to take the page tables from.
       */
      static void Initialize(PageAllocator& allocator);

      /**
       * @brief Returns the first address of the mapping area.
       * @return The start of the area; page-aligned.
       */
      [[nodiscard]] static VirtualAddress GetAreaStart();

      /**
       * @brief Returns the end of the mapping area.
       * @return One past the area's last byte; page-aligned.
       */
      [[nodiscard]] static VirtualAddress GetAreaEnd();

      /**
       * @brief Maps one page of the area to a physical frame.
       * @details Panics if either address is not page-aligned, `address` is
       *          outside the area, or `address` is already mapped.
       * @param address The page to map.
       * @param physical The frame to map it to.
       * @param options How to map it.
       */
      static void Map(
        VirtualAddress address,
        PhysicalAddress physical,
        KernelMappingOptions options = {}
      );

      /**
       * @brief Removes the mapping of one page of the area.
       * @details Panics if `address` is not page-aligned, is outside the area,
       *          or is not mapped.
       * @param address The page to unmap.
       */
      static void Unmap(VirtualAddress address);

      /**
       * @brief Looks up the physical address an address of the area maps to.
       * @details Panics if `address` is outside the area.
       * @param address Any address in the area.
       * @return The physical address, or `Error::NotFound` if its page is not
       *         mapped.
       */
      [[nodiscard]] static Result<PhysicalAddress> Translate(
        VirtualAddress address
      );
  };
}

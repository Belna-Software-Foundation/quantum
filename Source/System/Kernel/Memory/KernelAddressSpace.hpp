/**
 * @file System/Kernel/Memory/KernelAddressSpace.hpp
 * @brief Declares the kernel's own address space: virtually contiguous
 *        allocations, device mappings and temporary mappings of single pages.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/AddressSpace.hpp>
#include <Memory/Page.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/SlabCache.hpp>
#include <Memory/Types.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief
   *   The part of the kernel's addresses that is mapped page by page: the
   *   mapping area, above the direct map.
   * @details
   *   An @ref AddressSpace over the kernel's arch page tables. It hands out
   *   ranges of the area and maps them three ways:
   *   - @ref Allocate backs a range with fresh frames from any zone, HighMem
   *     first, so it can be larger than any physically contiguous block.
   *     @ref Free releases it.
   *   - @ref MapDevice maps physical memory the kernel does not own, uncached.
   *   - @ref MapPage makes one page reachable, through the direct map when it
   *     can and through the area otherwise.
   *   @ref Unmap undoes both of the last two. Every range ends with an unmapped
   *   guard page, so running off the end faults instead of touching the next
   *   range.
   */
  class KernelAddressSpace final : public AddressSpace {
    public:
      /**
       * @brief Starts managing the mapping area.
       * @details
       *   Call once, after the kernel's arch page tables are initialized.
       *   Panics if there is no memory to start with.
       * @param pageCache
       *   The cache that frames for @ref Allocate come from, and the memory
       *   for the records of all ranges.
       */
      void Initialize(PageCache& pageCache);

      /**
       * @brief Allocates virtually contiguous memory, backed page by page.
       * @param bytes The size; rounded up to whole pages.
       * @return The memory, page-aligned, or `nullptr` if `bytes` is 0 or
       *         there is not enough address space or memory.
       */
      [[nodiscard]] void* Allocate(Size bytes);

      /**
       * @brief Frees memory from @ref Allocate, unmapping it and returning its
       *        frames.
       * @details Does nothing for `nullptr`. Panics if `memory` did not come
       *          from @ref Allocate.
       * @param memory The memory to free.
       */
      void Free(void* memory);

      /**
       * @brief Maps physical memory the kernel does not own, such as a
       *        device's registers, uncached.
       * @param address The first byte to map; need not be page-aligned.
       * @param bytes How many bytes to map.
       * @return The virtual address of `address`, or `nullptr` if `bytes` is
       *         0 or there is not enough address space or memory.
       */
      [[nodiscard]] void* MapDevice(PhysicalAddress address, Size bytes);

      /**
       * @brief Makes one page reachable by the kernel.
       * @details Returns the page's direct map address when it has one, and
       *          maps it into the area otherwise, as HighMem needs. Panics for
       *          a page of an @ref Allocate block, which is mapped already.
       * @param page The page.
       * @return The page's first byte, or `nullptr` if it needs mapping and
       *         there is no address space or memory left for that.
       */
      [[nodiscard]] void* MapPage(Page& page);

      /**
       * @brief Undoes @ref MapDevice or @ref MapPage.
       * @details Does nothing for addresses outside the area, such as the
       *          direct map addresses @ref MapPage returns. Panics if `memory`
       *          came from @ref Allocate.
       * @param memory The address @ref MapDevice or @ref MapPage returned.
       */
      void Unmap(void* memory);

      /**
       * @brief Sets a page's bytes to 0.
       * @details The page must be one that @ref MapPage accepts.
       * @param page The page.
       * @return `false` if @ref MapPage failed.
       */
      [[nodiscard]] bool ClearPage(Page& page);

      /**
       * @brief Returns the cache that range records come from.
       * @details Every address space uses this one, so that they share slabs.
       * @return The cache, usable after @ref Initialize.
       */
      [[nodiscard]] SlabCache& GetRecordCache() {
        return RecordCache;
      }

    private:
      /**
       * @brief The cache that range records come from.
       */
      SlabCache RecordCache;
  };
}

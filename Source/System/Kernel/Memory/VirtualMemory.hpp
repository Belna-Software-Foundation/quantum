/**
 * @file System/Kernel/Memory/VirtualMemory.hpp
 * @brief Declares the kernel's mapping area: virtually contiguous allocations,
 *        device mappings and temporary mappings of single pages.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/Page.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/Types.hpp>
#include <Memory/VirtualRangeAllocator.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief What an address is to @ref Kernel::VirtualMemory.
   */
  enum class AreaAddressKind {
    /**
     * @brief Not in the mapping area.
     */
    Outside,

    /**
     * @brief In a part of the area that no range uses.
     */
    Unused,

    /**
     * @brief In one of a range's mapped pages.
     */
    Mapped,

    /**
     * @brief In the unmapped guard page after a range.
     */
    GuardPage
  };

  /**
   * @brief Where an address falls in the mapping area.
   */
  struct AreaAddress {
      /**
       * @brief What the address is.
       */
      AreaAddressKind Kind = AreaAddressKind::Outside;

      /**
       * @brief The first address of the range the address is in or guards;
       *        only for @ref AreaAddressKind::Mapped and
       *        @ref AreaAddressKind::GuardPage.
       */
      VirtualAddress RangeStart;

      /**
       * @brief The number of mapped pages in that range, less its guard
       *        page; only for @ref AreaAddressKind::Mapped and
       *        @ref AreaAddressKind::GuardPage.
       */
      Size RangePageCount = 0;
  };

  /**
   * @brief
   *   Manages the kernel's mapping area, the addresses above the direct map
   *   that the arch mapping area maps page by page.
   * @details
   *   Hands out ranges of the area and maps them three ways:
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
  class VirtualMemory {
    public:
      /**
       * @brief Starts managing the mapping area.
       * @details
       *   Call once, after the arch mapping area is initialized. Takes the
       *   bookkeeping for the area from the @p pageCache allocator, and panics
       *   if there is not enough memory for it.
       * @param pageCache The cache that frames for @ref Allocate come from.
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
       *         0 or there is not enough address space.
       */
      [[nodiscard]] void* MapDevice(PhysicalAddress address, Size bytes);

      /**
       * @brief Makes one page reachable by the kernel.
       * @details Returns the page's direct map address when it has one, and
       *          maps it into the area otherwise, as HighMem needs. Panics for
       *          a page of an @ref Allocate block, which is mapped already.
       * @param page The page.
       * @return The page's first byte, or `nullptr` if it needs mapping and
       *         there is no address space left.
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
       * @brief Counts the pages of the area not in use.
       * @return The number of free pages of address space.
       */
      [[nodiscard]] Size GetFreeAreaPageCount() const;

      /**
       * @brief Tells where an address falls in the area, to explain a fault.
       * @details
       *   Takes no lock, so it works while reporting a fault that happened
       *   while the area's bookkeeping was locked; nothing may change the area
       *   meanwhile (see @ref VirtualRangeAllocator::FindRange). Before
       *   @ref Initialize, every address is @ref AreaAddressKind::Outside.
       * @param address Any address.
       * @return Where the address falls.
       */
      [[nodiscard]] AreaAddress DescribeAddress(VirtualAddress address) const;

      /**
       * @brief Checks the area's bookkeeping; panics on an inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The cache that frames for @ref Allocate come from.
       */
      PageCache* Pages = nullptr;

      /**
       * @brief Which pages of the area are in use.
       */
      VirtualRangeAllocator Ranges;

      /**
       * @brief Reserves a range of the area with a guard page after it.
       * @param pageCount The number of pages to map in the range.
       * @return The range's first address, or an error from
       *         @ref VirtualRangeAllocator::Allocate.
       */
      [[nodiscard]] Result<VirtualAddress> Reserve(Size pageCount);

      /**
       * @brief Returns the number of mapped pages of a range in use.
       * @param start The range's first address.
       * @return The pages in the range, less its guard page.
       */
      [[nodiscard]] Size GetMappedPageCount(VirtualAddress start) const;

      /**
       * @brief Unmaps the first pages of a range from @ref Allocate, frees
       *        their frames, and releases the range.
       * @param start The range's first address.
       * @param pageCount How many of its pages are mapped.
       */
      void ReleaseAllocation(VirtualAddress start, Size pageCount);

      /**
       * @brief Returns the page that a mapped address of the area maps to.
       * @details Panics if the address is not mapped.
       * @param address A mapped page of the area.
       * @return The page, or `nullptr` if the frame is outside the page frame
       *         database, as device memory may be.
       */
      [[nodiscard]] Page* GetMappedPage(VirtualAddress address) const;
  };
}

/**
 * @file System/Kernel/Memory/PageAllocator.hpp
 * @brief Declares the physical page allocator: a buddy allocator per memory
 *        zone.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/BootMemoryMap.hpp>
#include <Memory/MemoryZone.hpp>
#include <Memory/Page.hpp>
#include <Memory/PageFrameDatabase.hpp>
#include <Memory/Types.hpp>
#include <Structures/LinkedList.hpp>
#include <Sync/Spinlock.hpp>

namespace Kernel {
  /**
   * @brief The physical page allocator: a buddy allocator per memory zone.
   * @details
   *   A block is `2^order` contiguous, naturally aligned frames, for order 0 up
   *   to @ref MaximumOrder (4 MiB). Free blocks are threaded through their
   *   first @ref Page. Each zone has its own free lists and lock; zone
   *   boundaries are multiples of the largest block, so no block straddles two
   *   zones.
   */
  class PageAllocator {
    public:
      /**
       * @brief The largest block order: `2^10` frames, 4 MiB.
       */
      static constexpr UInt32 MaximumOrder = 10;

      /**
       * @brief Returns the order of the smallest block that holds a number of
       *        pages.
       * @param pageCount The number of pages.
       * @return The smallest order for which `2^order` is at least
       *         `pageCount`: 0 for 0 or 1 pages. It can be above
       *         @ref MaximumOrder, which no block has.
       */
      [[nodiscard]] static constexpr UInt32 GetOrder(Size pageCount) {
        UInt32 order = 0;

        while ((Size(1) << order) < pageCount) {
          ++order;
        }

        return order;
      }

      /**
       * @brief
       *   Builds the page frame database and the free lists from the boot
       *   memory map.
       * @details
       *   Never hands out the low 1 MiB,
       *   @ref BootMemoryMap::RegionType::Reserved regions, or the database
       *   itself. The database is placed in direct-mapped usable memory,
       *   preferably above the @ref MemoryZone::DMA zone. Each zone's fallback
       *   reserve is set to 1/16 of its managed pages. Panics if the map has no
       *   usable memory, if the database does not fit, or if the direct map
       *   does not end on a 4 MiB boundary.
       * @param map The boot memory map.
       */
      void Initialize(const BootMemoryMap& map);

      /**
       * @brief Allocates `2^order` contiguous frames from `highestZone`,
       *        falling back to lower zones.
       * @details A lower zone is used only if it would keep its fallback
       *          reserve free afterwards. Panics if `order` is above
       *          @ref MaximumOrder.
       * @param order The block's order.
       * @param highestZone The highest zone the block may come from.
       * @return The block's first @ref Page, with a reference count of 1, or
       *         `nullptr` when no zone can satisfy the request.
       */
      [[nodiscard]] Page* AllocatePages(
        UInt32 order,
        MemoryZone highestZone = MemoryZone::Normal
      );

      /**
       * @brief Frees a block from @ref AllocatePages and merges it with free
       *        buddies.
       * @details Panics if `page` is `nullptr`, not in the database, not
       *          allocated, still in a @ref PageCache, or if `order` is above
       *          @ref MaximumOrder or does not match the allocation.
       * @param page The block's first @ref Page.
       * @param order The order the block was allocated with.
       */
      void FreePages(Page* page, UInt32 order);

      /**
       * @brief Takes up to `count` single pages from `zone` alone (no fallback)
       *        under one lock.
       * @details Ignores the fallback reserve.
       * @param zone The zone to take from.
       * @param pages Receives the allocated pages.
       * @param count The most pages to take.
       * @return How many pages it took.
       */
      [[nodiscard]] Size AllocatePageBatch(
        MemoryZone zone,
        Page** pages,
        Size count
      );

      /**
       * @brief Frees `count` single pages, all from one zone, under one lock.
       * @details Does nothing if `count` is 0. Panics if the pages are not all
       *          from one zone, or if a page is not allocated, is still in a
       *          @ref PageCache, or is not an order-0 block.
       * @param pages The order-0 pages to free.
       * @param count The number of entries in `pages`.
       */
      void FreePageBatch(Page* const* pages, Size count);

      /**
       * @brief Returns the page frame database.
       * @return The database describing every frame up to the highest usable
       *         one.
       */
      [[nodiscard]] const PageFrameDatabase& GetDatabase() const {
        return Database;
      }

      /**
       * @brief Returns how many pages are free in a zone.
       * @param zone The zone to query.
       * @return The number of pages on the zone's free lists.
       */
      [[nodiscard]] Size GetFreePageCount(MemoryZone zone) const;

      /**
       * @brief Returns the pages the zone manages: everything in it that is
       *        not reserved.
       * @param zone The zone to query.
       * @return The number of managed pages.
       */
      [[nodiscard]] Size GetManagedPageCount(MemoryZone zone) const;

      /**
       * @brief Returns the pages a fallback from a higher zone must leave
       *        free in this zone.
       * @param zone The zone to query.
       * @return The zone's fallback reserve, in pages.
       */
      [[nodiscard]] Size GetFallbackReserve(MemoryZone zone) const;

      /**
       * @brief Returns how many free blocks of one order a zone holds.
       * @param zone The zone to query.
       * @param order The block order; must not exceed @ref MaximumOrder.
       * @return The length of the zone's free list for `order`.
       */
      [[nodiscard]] Size GetFreeBlockCount(MemoryZone zone, UInt32 order) const;

      /**
       * @brief Checks the free lists and the page frame database against each
       *        other; panics on the first inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The allocator state for one memory zone.
       */
      struct Zone {
          /**
           * @brief The zone's first frame.
           */
          PageFrameNumber Start;

          /**
           * @brief One past the zone's last frame.
           */
          PageFrameNumber End;

          /**
           * @brief The free blocks of each order, linked through their first
           *        @ref Page.
           */
          LinkedList<Page> FreeLists[MaximumOrder + 1];

          /**
           * @brief The number of pages on all free lists.
           */
          Size FreePages = 0;

          /**
           * @brief Pages the zone manages: everything not reserved.
           */
          Size ManagedPages = 0;

          /**
           * @brief Pages a fallback from a higher zone must leave free.
           */
          Size FallbackReserve = 0;

          /**
           * @brief Guards the zone's state and its frames' block state.
           */
          mutable Spinlock Lock;
      };

      /**
       * @brief The @ref Page of every frame up to the highest usable one.
       */
      PageFrameDatabase Database;

      /**
       * @brief The state of each zone, indexed by @ref MemoryZone.
       */
      Zone Zones[MemoryZoneCount];

      /**
       * @brief Returns the state of a zone.
       * @param zone The zone.
       * @return The zone's state.
       */
      [[nodiscard]] Zone& GetZone(MemoryZone zone);

      /**
       * @brief Returns the state of a zone.
       * @param zone The zone.
       * @return The zone's state.
       */
      [[nodiscard]] const Zone& GetZone(MemoryZone zone) const;

      /**
       * @brief Returns the zone a frame lies in.
       * @details Valid once @ref SetUpZones has run; frames past the
       *          @ref MemoryZone::Normal zone are @ref MemoryZone::HighMem.
       * @param frame The frame.
       * @return The frame's zone.
       */
      [[nodiscard]] MemoryZone GetZoneContaining(PageFrameNumber frame) const;

      /**
       * @brief Sets each zone's bounds.
       * @details
       *   @ref MemoryZone::DMA ends at 16 MiB, @ref MemoryZone::Normal at the
       *   end of the direct map, and @ref MemoryZone::HighMem at `frameEnd`,
       *   each capped at the ones before. Panics if the direct map does not end
       *   on a 4 MiB boundary.
       * @param frameEnd One past the highest usable frame.
       */
      void SetUpZones(PageFrameNumber frameEnd);

      /**
       * @brief Adds a range of usable frames to the free lists and to their
       *        zones' managed page counts.
       * @details Cuts the range into the largest naturally aligned blocks that
       *          fit, never crossing a zone boundary.
       * @param start The range's first frame.
       * @param end One past the range's last frame.
       */
      void AddFreeRange(PageFrameNumber start, PageFrameNumber end);

      /**
       * @brief Removes a block of the given order from a zone's free lists,
       *        splitting a larger block if needed, and marks it
       *        @ref Page::BlockState::Allocated.
       * @details The caller holds `zone.Lock`.
       * @param zone The zone to take from.
       * @param order The block's order.
       * @return The block's first @ref Page, with a reference count of 1, or
       *         `nullptr` if the zone has no free block of `order` or larger.
       */
      [[nodiscard]] Page* TakeBlock(Zone& zone, UInt32 order);

      /**
       * @brief Checks an allocated block and returns it to a zone's free
       *        lists.
       * @details The caller holds `zone.Lock`. Panics if `page` is not
       *          allocated, is still in a @ref PageCache, or was allocated with
       *          another order.
       * @param zone The page's zone.
       * @param page The block's first @ref Page.
       * @param order The order the block was allocated with.
       */
      void ReleaseBlock(Zone& zone, Page& page, UInt32 order);

      /**
       * @brief Inserts a block into a zone's free lists, merging it with its
       *        buddy for as long as the buddy is a free block of the same
       *        order inside the zone.
       * @details Does not update the zone's free page count. The caller holds
       *          `zone.Lock`.
       * @param zone The block's zone.
       * @param frame The block's first frame.
       * @param order The block's order.
       */
      void ReturnBlock(Zone& zone, PageFrameNumber frame, UInt32 order);

      /**
       * @brief Marks a page as a free block and pushes it on a free list.
       * @param zone The page's zone.
       * @param page The block's first @ref Page.
       * @param order The block's order.
       */
      void InsertFree(Zone& zone, Page& page, UInt32 order);

      /**
       * @brief Unlinks a free block from a free list and marks its first page
       *        @ref Page::BlockState::Interior.
       * @param zone The page's zone.
       * @param page The block's first @ref Page.
       * @param order The block's order.
       */
      void RemoveFree(Zone& zone, Page& page, UInt32 order);

      /**
       * @brief Checks one zone's free lists and frames; panics on the first
       *        inconsistency.
       * @details The caller holds `zone.Lock`.
       * @param zone The zone's state.
       * @param kind Which zone it is.
       */
      void VerifyZone(const Zone& zone, MemoryZone kind) const;
  };
}

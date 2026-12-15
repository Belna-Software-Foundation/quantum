/**
 * @file System/Kernel/Memory/PageAllocator.cpp
 * @brief Implements the physical page allocator: a buddy allocator per memory
 *        zone.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/PageAllocator.hpp>
#include <New.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief The first frame above the low 1 MiB, which is never handed out.
     * @details The BIOS data area, the EBDA and option ROMs live in the low 1
     *          MiB.
     */
    constexpr PageFrameNumber LowMemoryEnd {(1024 * 1024) >> PageShift};

    /**
     * @brief The fraction of a zone's managed pages kept as its fallback
     *        reserve.
     * @details A zone used as a fallback keeps 1/16 of its pages for its own
     *          requests, so @ref MemoryZone::Normal allocations cannot drain
     *          the @ref MemoryZone::Dma zone.
     */
    constexpr Size FallbackReserveDivisor = 16;

    /**
     * @brief Returns the number of pages in a block.
     * @param order The block's order.
     * @return `2^order`.
     */
    constexpr Size BlockPages(UInt32 order) {
      return Size(1) << order;
    }

    static_assert(
      DmaZoneEnd.IsAligned(BlockPages(PageAllocator::MaximumOrder))
    );

    /**
     * @brief Returns a zone's index into per-zone arrays.
     * @param zone The zone.
     * @return The zone's index.
     */
    constexpr UInt32 IndexOf(MemoryZone zone) {
      return static_cast<UInt32>(zone);
    }

    /**
     * @brief Returns the lower of two frames.
     * @param left The first frame.
     * @param right The second frame.
     * @return The lower frame.
     */
    PageFrameNumber Minimum(PageFrameNumber left, PageFrameNumber right) {
      return left < right ? left : right;
    }

    /**
     * @brief Returns the higher of two frames.
     * @param left The first frame.
     * @param right The second frame.
     * @return The higher frame.
     */
    PageFrameNumber Maximum(PageFrameNumber left, PageFrameNumber right) {
      return left < right ? right : left;
    }

    /**
     * @brief Returns the first frame that starts at or above `address`, capped
     *        at `limit`.
     * @param address A physical address.
     * @param limit The highest frame to return.
     * @return The frame.
     */
    PageFrameNumber FrameAtOrAbove(UInt64 address, PageFrameNumber limit) {
      UInt64 frame = address >> PageShift;

      if ((address & (PageSize - 1)) != 0) {
        ++frame;
      }

      return frame < limit.GetValue() ? PageFrameNumber(frame) : limit;
    }

    /**
     * @brief Returns the frame that contains `address`, capped at `limit`.
     * @param address A physical address.
     * @param limit The highest frame to return.
     * @return The frame.
     */
    PageFrameNumber FrameAtOrBelow(UInt64 address, PageFrameNumber limit) {
      UInt64 frame = address >> PageShift;

      return frame < limit.GetValue() ? PageFrameNumber(frame) : limit;
    }

    /**
     * @brief Returns one past a region's last byte, saturating instead of
     *        wrapping past the top of the 64-bit address space.
     * @param region The region.
     * @return The region's end address.
     */
    UInt64 EndOf(const BootMemoryMap::Region& region) {
      UInt64 room = ~UInt64(0) - region.Base;

      return region.Base + (region.Length < room ? region.Length : room);
    }

    /**
     * @brief A half-open range of frames.
     */
    struct FrameRange {
        /**
         * @brief The range's first frame.
         */
        PageFrameNumber Start;

        /**
         * @brief One past the range's last frame.
         */
        PageFrameNumber End;
    };

    /**
     * @brief A small set of frame ranges, kept sorted with overlapping and
     *        adjacent ranges merged.
     * @details Fixed capacity: it is used before any allocator exists.
     */
    class FrameRangeList {
      public:
        /**
         * @brief Adds a range, merging it with any it overlaps or touches.
         * @details Ignores empty ranges. Panics if the list is full.
         * @param start The range's first frame.
         * @param end One past the range's last frame.
         */
        void Add(PageFrameNumber start, PageFrameNumber end) {
          if (!(start < end)) {
            return;
          } else if (Count == Capacity) {
            Panic("PageAllocator: too many memory ranges");
          } else {
            Size index = Count;

            while (index > 0 && start < Ranges[index - 1].Start) {
              Ranges[index] = Ranges[index - 1];
              --index;
            }

            Ranges[index] = FrameRange {start, end};
            ++Count;

            Merge();
          }
        }

        /**
         * @brief Returns the number of ranges.
         * @return The number of disjoint ranges in the list.
         */
        [[nodiscard]] Size GetCount() const {
          return Count;
        }

        /**
         * @brief Returns a range, in ascending order.
         * @param index The range's index; must be below @ref GetCount.
         * @return The range.
         */
        [[nodiscard]] const FrameRange& operator[](Size index) const {
          return Ranges[index];
        }

      private:
        /**
         * @brief The most ranges the list holds: every map region plus the
         *        low 1 MiB and the page frame database.
         */
        static constexpr Size Capacity = BootMemoryMap::MaximumRegions + 2;

        /**
         * @brief The ranges, sorted by @ref FrameRange::Start.
         */
        FrameRange Ranges[Capacity];

        /**
         * @brief The number of ranges in use.
         */
        Size Count = 0;

        /**
         * @brief Merges overlapping and adjacent ranges in the sorted array.
         */
        void Merge() {
          Size kept = 0;

          for (Size index = 1; index < Count; ++index) {
            if (Ranges[index].Start <= Ranges[kept].End) {
              Ranges[kept].End = Maximum(Ranges[kept].End, Ranges[index].End);
            } else {
              Ranges[++kept] = Ranges[index];
            }
          }

          Count = kept + 1;
        }
    };

    /**
     * @brief Calls `function(start, end)` for each part of `ranges` that no
     *        range in `excluded` covers, in ascending order.
     * @tparam Function A callable taking `(PageFrameNumber, PageFrameNumber)`.
     * @param ranges The ranges to walk.
     * @param excluded The ranges to skip.
     * @param function Called with each uncovered half-open range.
     */
    template<typename Function>
    void ForEachUncoveredRange(
      const FrameRangeList& ranges,
      const FrameRangeList& excluded,
      Function function
    ) {
      Size next = 0;

      for (Size index = 0; index < ranges.GetCount(); ++index) {
        PageFrameNumber start = ranges[index].Start;
        PageFrameNumber end = ranges[index].End;

        while (start < end) {
          while (next < excluded.GetCount() && excluded[next].End <= start) {
            ++next;
          }

          if (next == excluded.GetCount() || end <= excluded[next].Start) {
            function(start, end);

            break;
          } else {
            if (start < excluded[next].Start) {
              function(start, excluded[next].Start);
            }

            start = excluded[next].End;
          }
        }
      }
    }

    /**
     * @brief Finds `frameCount` free, direct-mapped frames for the page frame
     *        database, preferring memory above the @ref MemoryZone::Dma zone so
     *        it stays free for devices.
     * @details Panics if no uncovered usable range is large enough.
     * @param usable The usable frame ranges.
     * @param excluded The frame ranges that must not be used.
     * @param frameCount The number of contiguous frames needed.
     * @return The first frame of the placement.
     */
    PageFrameNumber PlaceDatabase(
      const FrameRangeList& usable,
      const FrameRangeList& excluded,
      Size frameCount
    ) {
      PageFrameNumber directMapEnd = Arch::PhysicalMemory::GetDirectMapEnd();
      PageFrameNumber floors[] = {DmaZoneEnd, PageFrameNumber(0)};

      for (PageFrameNumber floor : floors) {
        bool found = false;
        PageFrameNumber placement;

        ForEachUncoveredRange(
          usable,
          excluded,
          [&](PageFrameNumber start, PageFrameNumber end) {
            start = Maximum(start, floor);
            end = Minimum(end, directMapEnd);

            if (!found && start < end && end - start >= frameCount) {
              placement = start;
              found = true;
            }
          }
        );

        if (found) {
          return placement;
        }
      }

      Panic("PageAllocator: no room for the page frame database");
    }
  }

  void PageAllocator::Initialize(const BootMemoryMap& map) {
    PageFrameNumber addressableEnd = Arch::PhysicalMemory::GetAddressableEnd();
    FrameRangeList usable;
    FrameRangeList excluded;

    // Usable regions shrink to the whole frames inside them; reserved ones
    // grow to every frame they touch.
    for (Size index = 0; index < map.RegionCount; ++index) {
      const BootMemoryMap::Region& region = map.Regions[index];
      UInt64 end = EndOf(region);

      if (region.Type == BootMemoryMap::RegionType::Usable) {
        usable.Add(
          FrameAtOrAbove(region.Base, addressableEnd),
          FrameAtOrBelow(end, addressableEnd)
        );
      } else {
        excluded.Add(
          FrameAtOrBelow(region.Base, addressableEnd),
          FrameAtOrAbove(end, addressableEnd)
        );
      }
    }

    excluded.Add(PageFrameNumber(0), LowMemoryEnd);

    if (usable.GetCount() == 0) {
      Panic("PageAllocator: the boot memory map has no usable memory");
    } else {
      PageFrameNumber frameEnd = usable[usable.GetCount() - 1].End;
      Size databaseBytes = frameEnd.GetValue() * sizeof(Page);
      Size databaseFrames = (databaseBytes + PageSize - 1) >> PageShift;
      PageFrameNumber databaseStart =
        PlaceDatabase(usable, excluded, databaseFrames);

      excluded.Add(databaseStart, databaseStart + databaseFrames);

      Page* pages = Arch::PhysicalMemory::ToVirtual(databaseStart.ToAddress())
        .ToPointer<Page>();

      Database.Initialize(pages, frameEnd.GetValue());
      SetUpZones(frameEnd);

      // Every frame starts reserved; only the usable, unexcluded ranges are
      // then handed to the free lists.
      for (PageFrameNumber frame(0); frame < frameEnd; frame += 1) {
        Page* page = new (&pages[frame.GetValue()]) Page;

        page->Zone = GetZoneContaining(frame);
        page->State = Page::BlockState::Reserved;
      }

      ForEachUncoveredRange(
        usable,
        excluded,
        [&](PageFrameNumber start, PageFrameNumber end) {
          AddFreeRange(start, end);
        }
      );

      for (Zone& zone : Zones) {
        zone.FallbackReserve = zone.ManagedPages / FallbackReserveDivisor;
      }
    }
  }

  Page* PageAllocator::AllocatePages(UInt32 order, MemoryZone highestZone) {
    if (order > MaximumOrder) {
      Panic("AllocatePages: order is above MaximumOrder");
    } else {
      // Try the requested zone first, then each lower one. A lower zone keeps
      // its fallback reserve for requests that need it.
      UInt32 highest = IndexOf(highestZone);

      for (UInt32 step = 0; step <= highest; ++step) {
        Zone& zone = Zones[highest - step];
        SpinlockGuard guard(zone.Lock);
        bool isFallback = step != 0;

        if (
          isFallback &&
          zone.FreePages < BlockPages(order) + zone.FallbackReserve
        ) {
          continue;
        } else if (Page* page = TakeBlock(zone, order)) {
          return page;
        }
      }

      return nullptr;
    }
  }

  void PageAllocator::FreePages(Page* page, UInt32 order) {
    if (page == nullptr) {
      Panic("FreePages: the page is null");
    } else if (order > MaximumOrder) {
      Panic("FreePages: order is above MaximumOrder");
    } else {
      PageFrameNumber frame = Database.GetFrame(*page);

      if (!Database.Contains(frame)) {
        Panic("FreePages: the page is not in the page frame database");
      } else {
        Zone& zone = GetZone(page->Zone);
        SpinlockGuard guard(zone.Lock);

        ReleaseBlock(zone, *page, order);
      }
    }
  }

  Size PageAllocator::AllocatePageBatch(
    MemoryZone zone,
    Page** pages,
    Size count
  ) {
    Zone& state = GetZone(zone);
    SpinlockGuard guard(state.Lock);
    Size taken = 0;

    while (taken < count) {
      Page* page = TakeBlock(state, 0);

      if (page == nullptr) {
        break;
      } else {
        pages[taken++] = page;
      }
    }

    return taken;
  }

  void PageAllocator::FreePageBatch(Page* const* pages, Size count) {
    if (count == 0) {
      return;
    } else {
      Zone& zone = GetZone(pages[0]->Zone);
      SpinlockGuard guard(zone.Lock);

      for (Size index = 0; index < count; ++index) {
        if (pages[index]->Zone != pages[0]->Zone) {
          Panic("FreePageBatch: the pages are not all from one zone");
        } else {
          ReleaseBlock(zone, *pages[index], 0);
        }
      }
    }
  }

  Size PageAllocator::GetFreePageCount(MemoryZone zone) const {
    const Zone& state = GetZone(zone);
    SpinlockGuard guard(state.Lock);

    return state.FreePages;
  }

  Size PageAllocator::GetManagedPageCount(MemoryZone zone) const {
    const Zone& state = GetZone(zone);
    SpinlockGuard guard(state.Lock);

    return state.ManagedPages;
  }

  Size PageAllocator::GetFallbackReserve(MemoryZone zone) const {
    const Zone& state = GetZone(zone);
    SpinlockGuard guard(state.Lock);

    return state.FallbackReserve;
  }

  Size PageAllocator::GetFreeBlockCount(MemoryZone zone, UInt32 order) const {
    const Zone& state = GetZone(zone);
    SpinlockGuard guard(state.Lock);

    return state.FreeBlockCounts[order];
  }

  void PageAllocator::Verify() const {
    for (UInt32 index = 0; index < MemoryZoneCount; ++index) {
      const Zone& zone = Zones[index];
      SpinlockGuard guard(zone.Lock);

      VerifyZone(zone, static_cast<MemoryZone>(index));
    }
  }

  PageAllocator::Zone& PageAllocator::GetZone(MemoryZone zone) {
    return Zones[IndexOf(zone)];
  }

  const PageAllocator::Zone& PageAllocator::GetZone(MemoryZone zone) const {
    return Zones[IndexOf(zone)];
  }

  MemoryZone PageAllocator::GetZoneContaining(PageFrameNumber frame) const {
    if (frame < Zones[IndexOf(MemoryZone::Dma)].End) {
      return MemoryZone::Dma;
    } else if (frame < Zones[IndexOf(MemoryZone::Normal)].End) {
      return MemoryZone::Normal;
    } else {
      return MemoryZone::HighMem;
    }
  }

  void PageAllocator::SetUpZones(PageFrameNumber frameEnd) {
    PageFrameNumber directMapEnd =
      Minimum(Arch::PhysicalMemory::GetDirectMapEnd(), frameEnd);
    PageFrameNumber dmaEnd = Minimum(DmaZoneEnd, directMapEnd);

    // Zone boundaries are multiples of the largest block, so a naturally
    // aligned block never straddles two zones.
    if (
      !Arch::PhysicalMemory::GetDirectMapEnd()
        .IsAligned(BlockPages(MaximumOrder))
    ) {
      Panic("PageAllocator: the direct map does not end on a 4 MiB boundary");
    } else {
      Zones[IndexOf(MemoryZone::Dma)].Start = PageFrameNumber(0);
      Zones[IndexOf(MemoryZone::Dma)].End = dmaEnd;
      Zones[IndexOf(MemoryZone::Normal)].Start = dmaEnd;
      Zones[IndexOf(MemoryZone::Normal)].End = directMapEnd;
      Zones[IndexOf(MemoryZone::HighMem)].Start = directMapEnd;
      Zones[IndexOf(MemoryZone::HighMem)].End = frameEnd;
    }
  }

  void PageAllocator::AddFreeRange(PageFrameNumber start, PageFrameNumber end) {
    for (PageFrameNumber frame = start; frame < end; frame += 1) {
      Database.GetPage(frame).State = Page::BlockState::Interior;
    }

    // Cut the range into the largest naturally aligned blocks that fit, never
    // crossing a zone boundary. Freeing them merges neighbours from adjacent
    // map regions.
    while (start < end) {
      Zone& zone = GetZone(GetZoneContaining(start));
      Size room = Minimum(end, zone.End) - start;
      UInt32 order = MaximumOrder;

      while (
        order > 0 && (
          !start.IsAligned(BlockPages(order)) ||
          BlockPages(order) > room
        )
      ) {
        --order;
      }

      SpinlockGuard guard(zone.Lock);

      ReturnBlock(zone, start, order);

      zone.FreePages += BlockPages(order);
      zone.ManagedPages += BlockPages(order);
      start += BlockPages(order);
    }
  }

  Page* PageAllocator::TakeBlock(Zone& zone, UInt32 order) {
    UInt32 found = order;

    while (found <= MaximumOrder && zone.FreeLists[found] == nullptr) {
      ++found;
    }

    if (found > MaximumOrder) {
      return nullptr;
    } else {
      Page& page = *zone.FreeLists[found];
      PageFrameNumber frame = Database.GetFrame(page);

      RemoveFree(zone, page, found);

      // Split off upper halves until the block is the size asked for.
      while (found > order) {
        --found;
        InsertFree(zone, Database.GetPage(frame + BlockPages(found)), found);
      }

      page.State = Page::BlockState::Allocated;
      page.Order = static_cast<UInt8>(order);
      page.ReferenceCount = 1;
      zone.FreePages -= BlockPages(order);

      return &page;
    }
  }

  void PageAllocator::ReleaseBlock(Zone& zone, Page& page, UInt32 order) {
    if (!page.IsAllocated()) {
      Panic("FreePages: the page is not allocated (double free?)");
    } else if (page.Has(Page::Cached)) {
      Panic("FreePages: the page is still in a PageCache");
    } else if (page.Order != order) {
      Panic("FreePages: order does not match the allocation");
    } else {
      page.State = Page::BlockState::Interior;
      page.ReferenceCount = 0;

      ReturnBlock(zone, Database.GetFrame(page), order);

      zone.FreePages += BlockPages(order);
    }
  }

  void PageAllocator::ReturnBlock(
    Zone& zone,
    PageFrameNumber frame,
    UInt32 order
  ) {
    // Merge with the buddy for as long as it is a free block of the same
    // order inside this zone.
    while (order < MaximumOrder) {
      PageFrameNumber buddy(frame.GetValue() ^ BlockPages(order));

      if (buddy < zone.Start || zone.End < buddy + BlockPages(order)) {
        break;
      } else {
        Page& buddyPage = Database.GetPage(buddy);

        if (!buddyPage.IsFree() || buddyPage.Order != order) {
          break;
        } else {
          RemoveFree(zone, buddyPage, order);

          frame = Minimum(frame, buddy);
          ++order;
        }
      }
    }

    InsertFree(zone, Database.GetPage(frame), order);
  }

  void PageAllocator::InsertFree(Zone& zone, Page& page, UInt32 order) {
    page.State = Page::BlockState::Free;
    page.Order = static_cast<UInt8>(order);
    page.Previous = nullptr;
    page.Next = zone.FreeLists[order];

    if (page.Next != nullptr) {
      page.Next->Previous = &page;
    }

    zone.FreeLists[order] = &page;
    ++zone.FreeBlockCounts[order];
  }

  void PageAllocator::RemoveFree(Zone& zone, Page& page, UInt32 order) {
    if (page.Previous != nullptr) {
      page.Previous->Next = page.Next;
    } else {
      zone.FreeLists[order] = page.Next;
    }

    if (page.Next != nullptr) {
      page.Next->Previous = page.Previous;
    }

    page.Next = nullptr;
    page.Previous = nullptr;
    page.State = Page::BlockState::Interior;
    --zone.FreeBlockCounts[order];
  }

  void PageAllocator::VerifyZone(const Zone& zone, MemoryZone kind) const {
    Size freeBlocks = 0;
    Size freePages = 0;

    // Every free list entry must be a correctly marked, aligned block inside
    // the zone whose buddy is not also free at the same order (that pair
    // should have merged).
    for (UInt32 order = 0; order <= MaximumOrder; ++order) {
      Size count = 0;
      const Page* previous = nullptr;

      for (
        const Page* page = zone.FreeLists[order];
        page != nullptr;
        page = page->Next
      ) {
        PageFrameNumber frame = Database.GetFrame(*page);

        if (page->Previous != previous) {
          Panic("Verify: broken free list links");
        } else if (
          !page->IsFree() ||
          page->Order != order ||
          page->Zone != kind
        ) {
          Panic("Verify: free list entry is not marked as a free block");
        } else if (
          !frame.IsAligned(BlockPages(order)) ||
          frame < zone.Start ||
          zone.End < frame + BlockPages(order)
        ) {
          Panic("Verify: free block is misaligned or outside its zone");
        } else {
          PageFrameNumber buddy(frame.GetValue() ^ BlockPages(order));

          if (
            order < MaximumOrder &&
            zone.Start <= buddy &&
            buddy + BlockPages(order) <= zone.End
          ) {
            const Page& buddyPage = Database.GetPage(buddy);

            if (buddyPage.IsFree() && buddyPage.Order == order) {
              Panic("Verify: free buddies were not merged");
            }
          }

          if (++count > zone.End - zone.Start) {
            Panic("Verify: free list has a cycle");
          } else {
            previous = page;
          }
        }
      }

      if (count != zone.FreeBlockCounts[order]) {
        Panic("Verify: free block count is wrong");
      } else {
        freeBlocks += count;
        freePages += count << order;
      }
    }

    if (freePages != zone.FreePages) {
      Panic("Verify: free page count is wrong");
    } else {
      // Walk the zone's frames: each is reserved, or begins a free or allocated
      // block whose other pages carry no block marks. This catches overlapping
      // blocks and frames that were lost.
      Size headsFound = 0;
      Size managedPages = 0;
      PageFrameNumber frame = zone.Start;

      while (frame < zone.End) {
        const Page& page = Database.GetPage(frame);

        if (page.Zone != kind) {
          Panic("Verify: page is in the wrong zone");
        } else if (page.IsReserved()) {
          frame += 1;
        } else if (!page.IsFree() && !page.IsAllocated()) {
          Panic("Verify: page is neither free, allocated nor reserved");
        } else {
          bool isFree = page.IsFree();

          Size blockPages = BlockPages(page.Order);

          if (zone.End - frame < blockPages) {
            Panic("Verify: block runs past the end of its zone");
          } else {
            for (Size offset = 1; offset < blockPages; ++offset) {
              const Page& tail = Database.GetPage(frame + offset);

              if (tail.State != Page::BlockState::Interior) {
                Panic("Verify: blocks overlap");
              }
            }

            headsFound += isFree ? 1 : 0;
            managedPages += blockPages;
            frame += blockPages;
          }
        }
      }

      if (headsFound != freeBlocks) {
        Panic("Verify: free list entries and free pages disagree");
      } else if (managedPages != zone.ManagedPages) {
        Panic("Verify: managed page count is wrong");
      }
    }
  }
}

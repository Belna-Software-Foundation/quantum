/**
 * @file System/Kernel/Tests/Host/Memory/PageAllocatorTesting.hpp
 * @brief Helpers shared by the `PageAllocator` tests.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <vector>

#include <Memory/PageAllocator.hpp>
#include <Memory/PageCache.hpp>
#include <Tests/Host/Memory/TestMachines.hpp>

namespace Testing {
  using Kernel::MemoryZone;
  using Kernel::Page;
  using Kernel::PageAllocator;
  using Kernel::PageCache;
  using Kernel::PageFrameNumber;

  /**
   * @brief A fake machine's page allocator with a `PageCache` in front of it.
   */
  struct TestMemory {
      /** @brief The page allocator managing the fake machine's memory. */
      PageAllocator Allocator;

      /** @brief The per-CPU page cache in front of the allocator. */
      PageCache Cache;

      /**
       * @brief Resets the fake machine as a PC with the given amount of RAM
       *        and initializes the allocator and cache over it.
       * @param memoryBytes The total RAM of the machine, in bytes.
       */
      explicit TestMemory(UInt64 memoryBytes) {
        Allocator.Initialize(PersonalComputer(memoryBytes));
        Cache.Initialize(Allocator);
      }

      /**
       * @brief Checks the invariants of the cache, then of the allocator.
       */
      void Verify() const {
        Cache.Verify();
        Allocator.Verify();
      }
  };

  /**
   * @brief Looks up the frame number of a page in the allocator's page
   *        frame database.
   * @param allocator The allocator whose database holds the page.
   * @param page The page to look up.
   * @return The page frame number of the page.
   */
  inline PageFrameNumber GetFrame(const PageAllocator& allocator, Page* page) {
    return allocator.GetDatabase().GetFrame(*page);
  }

  /**
   * @brief Counts the free pages across all zones.
   * @param allocator The allocator to query.
   * @return The sum of the free page counts of the DMA, Normal and HighMem
   *         zones.
   */
  inline Size GetTotalFreePages(const PageAllocator& allocator) {
    return allocator.GetFreePageCount(MemoryZone::Dma) +
           allocator.GetFreePageCount(MemoryZone::Normal) +
           allocator.GetFreePageCount(MemoryZone::HighMem);
  }

  /**
   * @brief Counts the managed pages across all zones.
   * @param allocator The allocator to query.
   * @return The sum of the managed page counts of the DMA, Normal and
   *         HighMem zones.
   */
  inline Size GetTotalManagedPages(const PageAllocator& allocator) {
    return allocator.GetManagedPageCount(MemoryZone::Dma) +
           allocator.GetManagedPageCount(MemoryZone::Normal) +
           allocator.GetManagedPageCount(MemoryZone::HighMem);
  }

  /**
   * @brief Allocates single pages until every zone is empty, reserves
   *        included.
   * @details Each zone is drained by requests that name it, so no fallback
   *          reserve holds pages back.
   * @param allocator The allocator to drain.
   * @return Every page allocated, in allocation order.
   */
  inline std::vector<Page*> AllocateEverything(PageAllocator& allocator) {
    std::vector<Page*> pages;

    for (
      MemoryZone zone :
      {MemoryZone::HighMem, MemoryZone::Normal, MemoryZone::Dma}
    ) {
      while (Page* page = allocator.AllocatePages(0, zone)) {
        pages.push_back(page);
      }
    }

    return pages;
  }

  /**
   * @brief Frees every page in a list as a single page and empties the
   *        list.
   * @param allocator The allocator the pages came from.
   * @param pages The order-0 pages to free; cleared on return.
   */
  inline void FreeAll(PageAllocator& allocator, std::vector<Page*>& pages) {
    for (Page* page : pages) {
      allocator.FreePages(page, 0);
    }

    pages.clear();
  }

  /**
   * @brief A snapshot of the number of free blocks of each order in each
   *        zone.
   */
  struct FreeBlockShape {
      /** @brief The free block count, indexed by zone and then by order. */
      Size Counts[Kernel::MemoryZoneCount][PageAllocator::MaximumOrder + 1];

      /**
       * @brief Records the free block counts of an allocator.
       * @param allocator The allocator to snapshot.
       */
      explicit FreeBlockShape(const PageAllocator& allocator) {
        for (UInt32 zone = 0; zone < Kernel::MemoryZoneCount; ++zone) {
          for (
            UInt32 order = 0;
            order <= PageAllocator::MaximumOrder;
            ++order
          ) {
            Counts[zone][order] =
              allocator.GetFreeBlockCount(static_cast<MemoryZone>(zone), order);
          }
        }
      }

      /**
       * @brief Compares two snapshots count by count.
       * @param other The snapshot to compare against.
       * @return `true` if every zone and order has the same free block count.
       */
      bool operator==(const FreeBlockShape& other) const {
        for (UInt32 zone = 0; zone < Kernel::MemoryZoneCount; ++zone) {
          for (
            UInt32 order = 0;
            order <= PageAllocator::MaximumOrder;
            ++order
          ) {
            if (Counts[zone][order] != other.Counts[zone][order]) {
              return false;
            }
          }
        }

        return true;
      }
  };
}

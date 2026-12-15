/**
 * @file System/Kernel/Testing/Host/Memory/PageCacheTests.cpp
 * @brief Implements tests for the @ref Kernel::PageCache.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <atomic>
#include <random>
#include <thread>
#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(PageCacheRefillsABatchFromTheZone) {
  TestMemory memory(64 * MiB);
  Size freeBefore = memory.Allocator.GetFreePageCount(MemoryZone::Normal);
  Page* page = memory.Cache.AllocatePage();

  Assert(page != nullptr);
  Expect(page->IsAllocated() && !page->Has(Page::Cached));
  Expect(page->ReferenceCount == 1);
  Expect(
    memory.Allocator.GetFreePageCount(MemoryZone::Normal) ==
    freeBefore - PageCache::BatchSize
  );
  Expect(memory.Cache.GetCachedPageCount() == PageCache::BatchSize - 1);

  // The next allocations come from the cache, not the zone.
  Page* second = memory.Cache.AllocatePage();

  Expect(
    memory.Allocator.GetFreePageCount(MemoryZone::Normal) ==
    freeBefore - PageCache::BatchSize
  );

  memory.Cache.FreePage(page);
  memory.Cache.FreePage(second);
  memory.Verify();
}

TEST(PageCacheKeepsAtMostTheHighWatermark) {
  TestMemory memory(64 * MiB);
  std::vector<Page*> pages;

  for (int index = 0; index < 200; ++index) {
    pages.push_back(memory.Cache.AllocatePage());
  }

  for (Page* page : pages) {
    memory.Cache.FreePage(page);
  }

  Expect(memory.Cache.GetCachedPageCount() <= PageCache::HighWatermark);
  Expect(
    memory.Cache.GetCachedPageCount() >=
    PageCache::HighWatermark - PageCache::BatchSize
  );

  memory.Verify();
}

TEST(PageCacheDrainReturnsEverything) {
  TestMemory memory(64 * MiB);
  FreeBlockShape before(memory.Allocator);
  std::vector<Page*> pages;

  for (int index = 0; index < 50; ++index) {
    pages.push_back(memory.Cache.AllocatePage());
  }

  for (Page* page : pages) {
    memory.Cache.FreePage(page);
  }

  memory.Cache.DrainAll();

  Expect(memory.Cache.GetCachedPageCount() == 0);
  Expect(FreeBlockShape(memory.Allocator) == before);

  memory.Verify();
}

TEST(PageCachePanicsOnDoubleFree) {
  TestMemory memory(32 * MiB);
  Page* page = memory.Cache.AllocatePage();

  Assert(page != nullptr);

  memory.Cache.FreePage(page);

  ExpectPanic(memory.Cache.FreePage(page));
  ExpectPanic(memory.Allocator.FreePages(page, 0));

  memory.Verify();
}

TEST(PageCacheFallsBackWhenTheZoneIsEmpty) {
  TestMemory memory(8 * MiB);
  Page* page = memory.Cache.AllocatePage(MemoryZone::Normal);

  Assert(page != nullptr);
  Expect(page->Zone == MemoryZone::Dma);

  memory.Cache.FreePage(page);
  memory.Verify();
}

TEST(PageCacheDrainsOtherCPUsWhenOutOfMemory) {
  TestMemory memory(8 * MiB);

  // Another CPU frees pages into its own cache and goes away.
  std::thread([&] {
    std::vector<Page*> pages;

    for (int index = 0; index < 40; ++index) {
      pages.push_back(memory.Cache.AllocatePage(MemoryZone::Dma));
    }

    for (Page* page : pages) {
      memory.Cache.FreePage(page);
    }
  }).join();

  Expect(memory.Cache.GetCachedPageCount() > 0);

  // This CPU can still get every page.
  std::vector<Page*> pages;

  while (Page* page = memory.Cache.AllocatePage(MemoryZone::Dma)) {
    pages.push_back(page);
  }

  Expect(pages.size() == GetTotalManagedPages(memory.Allocator));

  for (Page* page : pages) {
    memory.Cache.FreePage(page);
  }

  memory.Cache.DrainAll();
  memory.Verify();
}

TEST(PageCacheSurvivesConcurrentUse) {
  constexpr int ThreadCount = 4;
  constexpr int StepsPerThread = 20'000;

  TestMemory memory(64 * MiB);
  FreeBlockShape before(memory.Allocator);
  std::vector<std::atomic<bool>> owned(
    memory.Allocator.GetDatabase().GetFrameCount()
  );
  std::atomic<int> overlaps = 0;
  std::vector<std::thread> threads;

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&, thread] {
      std::mt19937 random(thread + 1);
      std::vector<Page*> live;

      for (int step = 0; step < StepsPerThread; ++step) {
        if (live.empty() || random() % 2 == 0) {
          auto zone = static_cast<MemoryZone>(random() % MemoryZoneCount);
          Page* page = memory.Cache.AllocatePage(zone);

          if (page == nullptr) {
            continue;
          } else {
            if (
              owned[GetFrame(memory.Allocator, page).GetValue()]
                .exchange(true)
            ) {
              ++overlaps;
            }

            live.push_back(page);
          }
        } else {
          Page* page = live.back();

          live.pop_back();
          owned[GetFrame(memory.Allocator, page).GetValue()] = false;
          memory.Cache.FreePage(page);
        }
      }

      for (Page* page : live) {
        owned[GetFrame(memory.Allocator, page).GetValue()] = false;
        memory.Cache.FreePage(page);
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  Expect(overlaps == 0);

  memory.Verify();
  memory.Cache.DrainAll();

  Expect(FreeBlockShape(memory.Allocator) == before);

  memory.Verify();
}

/**
 * @file System/Kernel/Testing/Host/Memory/SlabCacheTests.cpp
 * @brief Implements tests for the @ref Kernel::SlabCache.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstring>
#include <mutex>
#include <random>
#include <set>
#include <thread>
#include <vector>

#include <Memory/SlabCache.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A fake machine with a magazine cache, ready for slab caches.
   */
  struct SlabTestMemory : TestMemory {
      /**
       * @brief The cache that magazines for slab caches come from.
       */
      SlabCache Magazines;

      /**
       * @brief Sets up the fake machine and initializes the magazine cache
       *        over its page cache.
       * @param memoryBytes The total RAM of the machine, in bytes.
       */
      explicit SlabTestMemory(UInt64 memoryBytes) : TestMemory(memoryBytes) {
        Magazines.Initialize(
          {
            .Name = "Test magazines",
            .ObjectSize = SlabCache::MagazineSize
          },
          Cache
        );
      }

      /**
       * @brief Drains every cached page back to the allocator and counts
       *        the free pages.
       * @return The pages free in the allocator once every cached page is
       *         returned.
       */
      Size FreePages() {
        Cache.DrainAll();

        return GetTotalFreePages(Allocator);
      }
  };

  /**
   * @brief A 64-byte test object with a constructor for slab caches.
   */
  struct Widget {
      /**
       * @brief Set to a fixed marker by @ref ConstructWidget.
       */
      UInt32 Magic;

      /**
       * @brief A use counter, zeroed by @ref ConstructWidget.
       */
      UInt32 Uses;

      /**
       * @brief Filler bringing the object to 64 bytes.
       */
      char Payload[56];
  };

  /**
   * @brief The number of times @ref ConstructWidget has run.
   */
  int WidgetsConstructed = 0;

  /**
   * @brief Slab cache constructor for @ref Widget objects.
   * @details Sets the @ref Widget::Magic marker, zeroes the @ref Widget::Uses
   *          counter and counts the call in @ref WidgetsConstructed.
   * @param object The uninitialized @ref Widget to construct.
   */
  void ConstructWidget(void* object) {
    auto* widget = static_cast<Widget*>(object);

    widget->Magic = 0x5749'4447;
    widget->Uses = 0;
    ++WidgetsConstructed;
  }
}

TEST(SlabCacheHandsOutDistinctAlignedObjects) {
  SlabTestMemory memory(64 * MiB);
  Size freeBefore = memory.FreePages();
  SlabCache cache;
  std::set<void*> objects;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 24,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  for (int index = 0; index < 1000; ++index) {
    void* object = cache.Allocate();

    Assert(object != nullptr);
    Expect(reinterpret_cast<UIntPtr>(object) % 8 == 0);
    Expect(objects.insert(object).second);

    std::memset(object, index & 0xFF, 24);
  }

  cache.Verify();

  for (void* object : objects) {
    cache.Free(object);
  }

  cache.Verify();
  cache.Reclaim();
  memory.Magazines.Reclaim();

  Expect(cache.GetSlabCount() == 0);
  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(SlabCacheSizesSlabsToLimitWaste) {
  SlabTestMemory memory(32 * MiB);
  SlabCache small;
  SlabCache large;

  small.Initialize(
    {
      .Name = "Small",
      .ObjectSize = 32
    },
    memory.Cache
  );
  large.Initialize(
    {
      .Name = "Large",
      .ObjectSize = 2048
    },
    memory.Cache
  );

  Expect(small.GetPagesPerSlab() == 1);
  Expect(small.GetObjectsPerSlab() >= 8);
  Expect(large.GetPagesPerSlab() > 1);
  Expect(
    large.GetObjectsPerSlab() * 2048 * 8 >=
    large.GetPagesPerSlab() * PageSize * 7
  );
}

TEST(SlabCacheRunsTheConstructorOncePerObject) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;
  std::vector<Widget*> widgets;

  WidgetsConstructed = 0;
  cache.Initialize(
    {
      .Name = "Widgets",
      .ObjectSize = sizeof(Widget),
      .Constructor = ConstructWidget,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  for (int index = 0; index < 100; ++index) {
    auto* widget = static_cast<Widget*>(cache.Allocate());

    Assert(widget != nullptr);
    Expect(widget->Magic == 0x5749'4447);

    ++widget->Uses;
    widgets.push_back(widget);
  }

  int constructed = WidgetsConstructed;

  Expect(constructed == int(cache.GetSlabCount() * cache.GetObjectsPerSlab()));

  for (Widget* widget : widgets) {
    cache.Free(widget);
  }

  // Reused objects keep their state; the constructor does not run again.
  for (int index = 0; index < 100; ++index) {
    auto* widget = static_cast<Widget*>(cache.Allocate());

    Expect(widget->Magic == 0x5749'4447);
    Expect(widget->Uses == 1);

    widgets[index] = widget;
  }

  Expect(WidgetsConstructed == constructed);

  for (Widget* widget : widgets) {
    cache.Free(widget);
  }

  cache.Verify();
}

TEST(SlabCacheMagazinesKeepFreedObjectsOnTheCPU) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;
  std::vector<void*> objects;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  for (Size index = 0; index < SlabCache::MagazineCapacity; ++index) {
    objects.push_back(cache.Allocate());
  }

  for (void* object : objects) {
    cache.Free(object);
  }

  Expect(cache.GetMagazineObjectCount() == SlabCache::MagazineCapacity);
  Expect(cache.Allocate() == objects.back());

  cache.Free(objects.back());
  cache.Verify();
}

TEST(SlabCacheDepotPassesMagazinesBetweenCPUs) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;
  std::vector<void*> objects;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  for (int index = 0; index < 100; ++index) {
    objects.push_back(cache.Allocate());
  }

  Size slabs = cache.GetSlabCount();

  // Another CPU frees them; full magazines go to the depot.
  std::thread([&] {
    for (void* object : objects) {
      cache.Free(object);
    }
  }).join();

  Expect(cache.GetMagazineObjectCount() > 0);

  // This CPU gets them back from the depot without new slabs.
  for (void*& object : objects) {
    object = cache.Allocate();
  }

  Expect(cache.GetSlabCount() == slabs);

  cache.Verify();

  for (void* object : objects) {
    cache.Free(object);
  }
}

TEST(SlabCacheReclaimFreesEmptySlabs) {
  SlabTestMemory memory(32 * MiB);
  Size freeBefore = memory.FreePages();
  SlabCache cache;
  std::vector<void*> objects;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 512,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  for (int index = 0; index < 500; ++index) {
    objects.push_back(cache.Allocate());
  }

  for (void* object : objects) {
    cache.Free(object);
  }

  Expect(cache.GetSlabCount() > 0);
  Expect(cache.Reclaim() > 0);
  Expect(cache.GetSlabCount() == 0);
  Expect(cache.GetMagazineObjectCount() == 0);

  memory.Magazines.Reclaim();

  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(SlabCacheDetectsWritesAfterFree) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  auto* object = static_cast<UInt8*>(cache.Allocate());

  cache.Free(object);
  object[20] = 0;

  ExpectPanic(static_cast<void>(cache.Allocate()));
}

TEST(SlabCacheDetectsDoubleFree) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  void* object = cache.Allocate();

  cache.Free(object);

  ExpectPanic(cache.Free(object));

  cache.Verify();
}

TEST(SlabCacheRejectsForeignObjects) {
  SlabTestMemory memory(32 * MiB);
  SlabCache first;
  SlabCache second;

  first.Initialize(
    {
      .Name = "First",
      .ObjectSize = 64
    },
    memory.Cache
  );
  second.Initialize(
    {
      .Name = "Second",
      .ObjectSize = 64
    },
    memory.Cache
  );

  auto* object = static_cast<UInt8*>(first.Allocate());

  ExpectPanic(second.Free(object));
  ExpectPanic(first.Free(object + 8));

  first.Free(object);
  first.Verify();
  second.Verify();
}

TEST(SlabCacheCountsInDebugBuilds) {
  SlabTestMemory memory(32 * MiB);
  SlabCache cache;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 64
    },
    memory.Cache
  );

  void* first = cache.Allocate();
  void* second = cache.Allocate();

  cache.Free(first);

  SlabCache::Statistics statistics = cache.GetStatistics();

  Expect(statistics.Allocations == 2);
  Expect(statistics.Frees == 1);
  Expect(statistics.SlabsCreated == 1);

  cache.Free(second);
}

TEST(SlabCacheMatchesReferenceModelUnderRandomOperations) {
  SlabTestMemory memory(64 * MiB);
  Size freeBefore = memory.FreePages();
  SlabCache cache;
  std::mt19937 random(7);
  std::vector<std::pair<UInt8*, UInt8>> live;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 100,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  // Each live object is filled with its own byte; an overlap or stray write
  // shows up as a wrong byte when the object is freed.
  for (int step = 0; step < 30'000; ++step) {
    if (live.empty() || random() % 100 < 55) {
      auto* object = static_cast<UInt8*>(cache.Allocate());
      auto fill = static_cast<UInt8>(random());

      Assert(object != nullptr);

      std::memset(object, fill, 100);
      live.emplace_back(object, fill);
    } else {
      Size index = random() % live.size();
      auto [object, fill] = live[index];

      for (Size offset = 0; offset < 100; ++offset) {
        Assert(object[offset] == fill);
      }

      live[index] = live.back();
      live.pop_back();
      cache.Free(object);
    }

    if (step % 1000 == 0) {
      cache.Verify();
    }

    if (step % 7000 == 0) {
      cache.Reclaim();
    }
  }

  for (auto [object, fill] : live) {
    cache.Free(object);
  }

  cache.Reclaim();
  memory.Magazines.Reclaim();

  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(SlabCacheSurvivesConcurrentUse) {
  constexpr int ThreadCount = 4;
  constexpr int StepsPerThread = 20'000;

  SlabTestMemory memory(64 * MiB);
  SlabCache cache;
  std::vector<std::thread> threads;

  cache.Initialize(
    {
      .Name = "Test",
      .ObjectSize = 48,
      .Magazines = &memory.Magazines
    },
    memory.Cache
  );

  // Threads hand some of their objects to the next thread to free, so
  // objects move between CPUs through the depot.
  std::vector<std::vector<void*>> handOff(ThreadCount);
  std::vector<std::mutex> handOffLocks(ThreadCount);

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&, thread] {
      std::mt19937 random(thread + 1);
      std::vector<std::pair<UInt8*, UInt8>> live;

      for (int step = 0; step < StepsPerThread; ++step) {
        Size choice = random() % 100;

        if (live.empty() || choice < 50) {
          auto* object = static_cast<UInt8*>(cache.Allocate());
          auto fill = static_cast<UInt8>(thread * 16 + step % 16);

          std::memset(object, fill, 48);
          live.emplace_back(object, fill);
        } else if (choice < 80) {
          auto [object, fill] = live.back();

          live.pop_back();

          Expect(object[47] == fill);

          cache.Free(object);
        } else {
          auto [object, fill] = live.back();
          int next = (thread + 1) % ThreadCount;

          live.pop_back();
          std::lock_guard guard(handOffLocks[next]);
          handOff[next].push_back(object);
        }

        if (step % 100 == 0) {
          std::vector<void*> received;

          {
            std::lock_guard guard(handOffLocks[thread]);
            received.swap(handOff[thread]);
          }

          for (void* object : received) {
            cache.Free(object);
          }
        }
      }

      for (auto [object, fill] : live) {
        cache.Free(object);
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  for (std::vector<void*>& objects : handOff) {
    for (void* object : objects) {
      cache.Free(object);
    }
  }

  cache.Verify();
  cache.Reclaim();

  Expect(cache.GetSlabCount() == 0);

  memory.Verify();
}

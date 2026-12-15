/**
 * @file System/Kernel/Testing/Host/Memory/HeapTests.cpp
 * @brief Implements tests for the kernel heap.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstring>
#include <random>
#include <thread>
#include <vector>

#include <Arch.hpp>
#include <Memory/Heap.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A fake machine with a heap over its page cache.
   */
  struct HeapTestMemory : TestMemory {
      /**
       * @brief The heap under test.
       */
      Heap TestHeap;

      /**
       * @brief Sets up the fake machine and initializes the heap over its
       *        page cache.
       * @param memoryBytes The total RAM of the machine, in bytes.
       */
      explicit HeapTestMemory(UInt64 memoryBytes) : TestMemory(memoryBytes) {
        TestHeap.Initialize(Cache);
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
   * @brief Checks whether a pointer is a multiple of an alignment.
   * @param memory The pointer to check.
   * @param alignment The alignment in bytes.
   * @return `true` if the address of `memory` is a multiple of
   *         @p alignment.
   */
  bool IsAligned(void* memory, Size alignment) {
    return reinterpret_cast<UIntPtr>(memory) % alignment == 0;
  }
}

TEST(HeapServesSmallRequestsFromSizeClasses) {
  HeapTestMemory memory(32 * MiB);

  for (Size bytes : {1, 7, 8, 9, 100, 1000, 2047, 2048}) {
    void* object = memory.TestHeap.Allocate(bytes);

    Assert(object != nullptr);
    Expect(IsAligned(object, 8));

    std::memset(object, 0xAB, bytes);
    memory.TestHeap.Free(object);
  }

  // A 100-byte request comes from the 128-byte class.
  Expect(memory.TestHeap.GetSizeClass(4).GetObjectSize() == 128);
  Expect(memory.TestHeap.GetSizeClass(4).GetStatistics().Allocations == 1);

  memory.TestHeap.Verify();
}

TEST(HeapServesLargeRequestsWithPages) {
  HeapTestMemory memory(32 * MiB);
  Size freeBefore = memory.FreePages();
  void* threePages = memory.TestHeap.Allocate(3 * PageSize);
  void* onePage = memory.TestHeap.Allocate(2049);

  Assert(threePages != nullptr && onePage != nullptr);
  Expect(IsAligned(threePages, PageSize));
  Expect(IsAligned(onePage, PageSize));

  std::memset(threePages, 0xCD, 3 * PageSize);

  // Three pages round up to a four-page block.
  Expect(memory.FreePages() == freeBefore - 4 - 1);

  memory.TestHeap.Free(threePages);
  memory.TestHeap.Free(onePage);

  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(HeapIgnoresNull) {
  HeapTestMemory memory(32 * MiB);

  memory.TestHeap.Free(nullptr);
  memory.TestHeap.Verify();
}

TEST(HeapRejectsMemoryItDidNotAllocate) {
  HeapTestMemory memory(32 * MiB);
  Page* page = memory.Cache.AllocatePage();
  PhysicalAddress address = GetFrame(memory.Allocator, page).ToAddress();
  void* foreign = Arch::PhysicalMemory::ToVirtual(address).ToPointer<void>();
  auto* object = static_cast<UInt8*>(memory.TestHeap.Allocate(64));
  UInt32 local = 0;

  ExpectPanic(memory.TestHeap.Free(foreign));
  ExpectPanic(memory.TestHeap.Free(object + 4));
  ExpectPanic(memory.TestHeap.Free(&local));

  memory.TestHeap.Free(object);
  memory.Cache.FreePage(page);
  memory.Verify();
}

TEST(HeapReturnsEverythingAfterRandomUse) {
  HeapTestMemory memory(64 * MiB);
  Size freeBefore = memory.FreePages();
  std::mt19937 random(3);
  std::vector<std::pair<UInt8*, Size>> live;

  for (int step = 0; step < 20'000; ++step) {
    if (live.empty() || random() % 100 < 55) {
      // Mostly small requests, sometimes a few pages.
      Size bytes =
        random() % 10 == 0 ? random() % (5 * PageSize) + 1 : random() % 300 + 1;
      auto* memoryBlock = static_cast<UInt8*>(memory.TestHeap.Allocate(bytes));

      Assert(memoryBlock != nullptr);

      memoryBlock[0] = static_cast<UInt8>(bytes);
      memoryBlock[bytes - 1] = static_cast<UInt8>(bytes);
      live.emplace_back(memoryBlock, bytes);
    } else {
      Size index = random() % live.size();
      auto [block, bytes] = live[index];

      Expect(block[0] == static_cast<UInt8>(bytes));
      Expect(block[bytes - 1] == static_cast<UInt8>(bytes));

      live[index] = live.back();
      live.pop_back();
      memory.TestHeap.Free(block);
    }

    if (step % 2000 == 0) {
      memory.TestHeap.Verify();
    }
  }

  for (auto [block, bytes] : live) {
    memory.TestHeap.Free(block);
  }

  memory.TestHeap.Reclaim();

  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(HeapSurvivesConcurrentUse) {
  constexpr int ThreadCount = 4;
  constexpr int StepsPerThread = 10'000;

  HeapTestMemory memory(64 * MiB);
  Size freeBefore = memory.FreePages();
  std::vector<std::thread> threads;

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&, thread] {
      std::mt19937 random(thread + 1);
      std::vector<void*> live;

      for (int step = 0; step < StepsPerThread; ++step) {
        if (live.empty() || random() % 2 == 0) {
          Size bytes = random() % 20 == 0 ? 3 * PageSize : random() % 512 + 1;

          live.push_back(memory.TestHeap.Allocate(bytes));
        } else {
          memory.TestHeap.Free(live.back());
          live.pop_back();
        }
      }

      for (void* block : live) {
        memory.TestHeap.Free(block);
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  memory.TestHeap.Verify();
  memory.TestHeap.Reclaim();

  Expect(memory.FreePages() == freeBefore);

  memory.Verify();
}

TEST(KernelHeapAllocatesAndFrees) {
  HeapTestMemory memory(32 * MiB);

  KernelHeap.Initialize(memory.Cache);

  void* block = KernelHeap.Allocate(40);

  Expect(block != nullptr);

  KernelHeap.Free(block);
  KernelHeap.Reclaim();
}

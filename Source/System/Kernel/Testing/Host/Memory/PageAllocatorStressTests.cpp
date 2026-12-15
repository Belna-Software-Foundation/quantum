/**
 * @file System/Kernel/Testing/Host/Memory/PageAllocatorStressTests.cpp
 * @brief Implements randomized stress tests for the @ref Kernel::PageAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <atomic>
#include <random>
#include <thread>
#include <vector>

#include <Arch.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>
#include <Testing/Host/Memory/TestMachines.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A live block allocated during a stress run.
   */
  struct Allocation {
      /**
       * @brief The first page of the block.
       */
      Page* Block;

      /**
       * @brief The order of the block.
       */
      UInt32 Order;
  };

  /**
   * @brief What the allocator should be doing, tracked independently.
   * @details Records which frames are handed out and checks each allocation
   *          against the zones its request allowed.
   */
  class ReferenceModel {
    public:
      /**
       * @brief Creates a model with no frames owned.
       * @param allocator The allocator being modeled.
       */
      explicit ReferenceModel(const PageAllocator& allocator)
        : Allocator(allocator),
          Owned(allocator.GetDatabase().GetFrameCount(), false) {}

      /**
       * @brief Checks a fresh allocation and records its frames as owned.
       * @details Expects the block to be aligned to its order, to come from a
       *          zone no higher than requested, and to cover only unowned,
       *          unreserved frames of a single zone.
       * @param page The first page of the allocated block.
       * @param order The order of the block.
       * @param highestZone The highest zone the request allowed.
       */
      void Allocated(Page* page, UInt32 order, MemoryZone highestZone) {
        PageFrameNumber start = GetFrame(Allocator, page);

        Expect(start.IsAligned(Size(1) << order));
        Expect(page->Zone <= highestZone);

        for (Size offset = 0; offset < (Size(1) << order); ++offset) {
          PageFrameNumber frame = start + offset;
          const Page& framePage = Allocator.GetDatabase().GetPage(frame);

          Expect(!Owned[frame.GetValue()]);
          Expect(!framePage.IsReserved());
          Expect(framePage.Zone == page->Zone);

          Owned[frame.GetValue()] = true;
        }

        OwnedPages += Size(1) << order;
      }

      /**
       * @brief Records the frames of a block as no longer owned.
       * @param page The first page of the block being freed.
       * @param order The order of the block.
       */
      void Freed(Page* page, UInt32 order) {
        PageFrameNumber start = GetFrame(Allocator, page);

        for (Size offset = 0; offset < (Size(1) << order); ++offset) {
          Owned[(start + offset).GetValue()] = false;
        }

        OwnedPages -= Size(1) << order;
      }

      /**
       * @brief Returns the number of pages currently owned.
       * @return The number of pages handed out and not yet freed.
       */
      [[nodiscard]] Size GetOwnedPages() const {
        return OwnedPages;
      }

    private:
      /**
       * @brief The allocator being modeled.
       */
      const PageAllocator& Allocator;

      /**
       * @brief Whether each frame is handed out, indexed by frame number.
       */
      std::vector<bool> Owned;

      /**
       * @brief The number of pages currently handed out.
       */
      Size OwnedPages = 0;
  };

  /**
   * @brief Picks a memory zone uniformly at random.
   * @param random The random number generator to draw from.
   * @return A random memory zone.
   */
  MemoryZone RandomZone(std::mt19937& random) {
    return static_cast<MemoryZone>(random() % MemoryZoneCount);
  }

  /**
   * @brief Picks a random block order, biased towards small orders.
   * @details Small orders are far more common, as in a real kernel: each order
   *          above zero is a further one-in-three chance, up to
   *          @ref Kernel::PageAllocator::MaximumOrder.
   * @param random The random number generator to draw from.
   * @return A random order no greater than
   *         @ref Kernel::PageAllocator::MaximumOrder.
   */
  UInt32 RandomOrder(std::mt19937& random) {
    UInt32 order = 0;

    while (order < PageAllocator::MaximumOrder && random() % 3 == 0) {
      ++order;
    }

    return order;
  }

  /**
   * @brief
   *   Runs 20,000 random allocations and frees against a fresh allocator,
   *   checked against a @ref ReferenceModel.
   * @details
   *   The direct map ends at half of memory, so HighMem is populated. Free page
   *   totals are checked every step and the allocator is verified every 500
   *   steps. Once everything is freed, the free block shape must match the
   *   initial one.
   * @param seed The seed of the random number generator.
   * @param memoryBytes The total RAM of the fake machine, in bytes.
   */
  void RunRandomOperations(UInt32 seed, UInt64 memoryBytes) {
    PageAllocator allocator;
    BootMemoryMap map = PersonalComputer(memoryBytes);

    SetFakeDirectMapEnd(PageFrameNumber((memoryBytes / 2) >> PageShift));
    allocator.Initialize(map);

    FreeBlockShape initialShape(allocator);
    Size managed = GetTotalManagedPages(allocator);
    ReferenceModel model(allocator);
    std::vector<Allocation> live;
    std::mt19937 random(seed);

    for (UInt32 step = 0; step < 20'000; ++step) {
      bool allocate = live.empty() || random() % 100 < 55;

      if (allocate) {
        UInt32 order = RandomOrder(random);
        MemoryZone zone = RandomZone(random);

        if (Page* page = allocator.AllocatePages(order, zone)) {
          model.Allocated(page, order, zone);
          live.push_back(Allocation {page, order});
        }
      } else {
        Size index = random() % live.size();
        Allocation allocation = live[index];

        live[index] = live.back();
        live.pop_back();
        model.Freed(allocation.Block, allocation.Order);
        allocator.FreePages(allocation.Block, allocation.Order);
      }

      Expect(GetTotalFreePages(allocator) + model.GetOwnedPages() == managed);

      if (step % 500 == 0) {
        allocator.Verify();
      }
    }

    for (const Allocation& allocation : live) {
      allocator.FreePages(allocation.Block, allocation.Order);
    }

    allocator.Verify();

    Expect(GetTotalFreePages(allocator) == managed);
    Expect(FreeBlockShape(allocator) == initialShape);
  }
}

TEST(PageAllocatorMatchesReferenceModelUnderRandomOperations) {
  for (UInt32 seed = 1; seed <= 4; ++seed) {
    RunRandomOperations(seed, 64 * MiB);
  }
}

TEST(PageAllocatorMatchesReferenceModelUnderMemoryPressure) {
  // An 8 MiB machine runs out of memory constantly.
  for (UInt32 seed = 1; seed <= 4; ++seed) {
    RunRandomOperations(seed, 8 * MiB);
  }
}

TEST(PageAllocatorSurvivesConcurrentUse) {
  constexpr int ThreadCount = 4;
  constexpr int StepsPerThread = 5'000;

  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(64 * MiB));

  FreeBlockShape initialShape(allocator);
  Size frameCount = allocator.GetDatabase().GetFrameCount();
  std::vector<std::atomic<bool>> owned(frameCount);
  std::atomic<int> overlaps = 0;
  std::vector<std::thread> threads;

  for (int thread = 0; thread < ThreadCount; ++thread) {
    threads.emplace_back([&, thread] {
      std::mt19937 random(thread + 1);
      std::vector<Allocation> live;

      for (int step = 0; step < StepsPerThread; ++step) {
        if (live.empty() || random() % 2 == 0) {
          UInt32 order = RandomOrder(random);
          Page* page = allocator.AllocatePages(order, RandomZone(random));

          if (page == nullptr) {
            continue;
          } else {
            PageFrameNumber start = GetFrame(allocator, page);

            for (Size offset = 0; offset < (Size(1) << order); ++offset) {
              if (owned[(start + offset).GetValue()].exchange(true)) {
                ++overlaps;
              }
            }

            live.push_back(Allocation {page, order});
          }
        } else {
          Allocation allocation = live.back();
          PageFrameNumber start = GetFrame(allocator, allocation.Block);

          live.pop_back();

          for (
            Size offset = 0;
            offset < (Size(1) << allocation.Order);
            ++offset
          ) {
            owned[(start + offset).GetValue()] = false;
          }

          allocator.FreePages(allocation.Block, allocation.Order);
        }
      }

      for (const Allocation& allocation : live) {
        PageFrameNumber start = GetFrame(allocator, allocation.Block);

        for (
          Size offset = 0;
          offset < (Size(1) << allocation.Order);
          ++offset
        ) {
          owned[(start + offset).GetValue()] = false;
        }

        allocator.FreePages(allocation.Block, allocation.Order);
      }
    });
  }

  for (std::thread& thread : threads) {
    thread.join();
  }

  Expect(overlaps == 0);

  allocator.Verify();

  Expect(FreeBlockShape(allocator) == initialShape);
}

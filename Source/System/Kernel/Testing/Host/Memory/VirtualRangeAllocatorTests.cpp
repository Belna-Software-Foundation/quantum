/**
 * @file System/Kernel/Testing/Host/Memory/VirtualRangeAllocatorTests.cpp
 * @brief Implements tests for the @ref Kernel::VirtualRangeAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <random>
#include <utility>
#include <vector>

#include <Memory/VirtualRangeAllocator.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Where the test spans start; never touched, only counted.
   */
  constexpr VirtualAddress SpanStart {0x4000'0000};

  /**
   * @brief A @ref Kernel::VirtualRangeAllocator on a fake machine of its own.
   */
  struct TestSpan {
      /**
       * @brief The machine's memory.
       */
      TestMemory Memory {64 * MiB};

      /**
       * @brief The cache that the allocator's records come from.
       */
      SlabCache RecordCache;

      /**
       * @brief The allocator under test.
       */
      VirtualRangeAllocator Ranges;

      /**
       * @brief Starts a span of `pageCount` free pages.
       * @param pageCount The number of pages in the span.
       * @param start The span's first address.
       * @param constructor Called for each record when its slab is created.
       */
      explicit TestSpan(
        Size pageCount,
        VirtualAddress start = SpanStart,
        SlabCache::ConstructorFunction constructor = nullptr
      ) {
        RecordCache.Initialize(
          {
            .Name = "Test ranges",
            .ObjectSize = VirtualRangeAllocator::RecordSize,
            .Constructor = constructor
          },
          Memory.Cache
        );
        Ranges.Initialize(start, pageCount, RecordCache);
      }

      /**
       * @brief Allocates a range and returns its first page's index.
       * @details Records a failure and returns `~Size(0)` if allocation
       *          fails.
       * @param pageCount The number of pages.
       * @return The index of the range's first page.
       */
      Size AllocateIndex(Size pageCount) {
        Result<VirtualAddress> range = Ranges.Allocate(pageCount);

        Expect(range.HasValue());

        return range ? Size(range.GetValue() - SpanStart) / PageSize : ~Size(0);
      }
  };

  /**
   * @brief Returns the address of a page of the test span.
   * @param index The page's index.
   * @return Its address.
   */
  VirtualAddress PageAt(Size index) {
    return SpanStart + index * PageSize;
  }
}

TEST(VirtualRangeAllocatorAllocatesFirstFit) {
  TestSpan span(64);

  Expect(span.AllocateIndex(3) == 0);
  Expect(span.AllocateIndex(5) == 3);
  Expect(span.Ranges.GetFreePageCount() == 56);
  Expect(span.Ranges.GetRangePageCount(PageAt(3)) == 5);

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorReusesFreedRanges) {
  TestSpan span(64);

  span.AllocateIndex(4);
  span.AllocateIndex(4);

  Expect(span.Ranges.Free(PageAt(0)) == 4);
  Expect(span.AllocateIndex(2) == 0);
  Expect(span.AllocateIndex(2) == 2);
  Expect(span.AllocateIndex(1) == 8);

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorKeepsAdjacentRangesApart) {
  TestSpan span(16);

  span.AllocateIndex(1);
  span.AllocateIndex(1);
  span.AllocateIndex(3);

  Expect(span.Ranges.GetRangePageCount(PageAt(0)) == 1);
  Expect(span.Ranges.GetRangePageCount(PageAt(1)) == 1);
  Expect(span.Ranges.Free(PageAt(1)) == 1);
  Expect(span.Ranges.GetRangePageCount(PageAt(0)) == 1);
  Expect(span.Ranges.GetRangePageCount(PageAt(2)) == 3);

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorFindsTheFirstGapThatFits) {
  TestSpan span(10);

  for (Size index = 0; index < 10; ++index) {
    span.AllocateIndex(1);
  }

  span.Ranges.Free(PageAt(2));
  span.Ranges.Free(PageAt(5));
  span.Ranges.Free(PageAt(6));

  Expect(span.AllocateIndex(2) == 5);
  Expect(span.AllocateIndex(1) == 2);
  Expect(span.Ranges.Allocate(1).GetError() == Error::OutOfMemory);

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorFillsTheWholeSpan) {
  TestSpan span(100);

  Expect(span.AllocateIndex(64) == 0);
  Expect(span.AllocateIndex(36) == 64);
  Expect(span.Ranges.GetFreePageCount() == 0);

  span.Ranges.Free(PageAt(64));

  Expect(span.AllocateIndex(1) == 64);

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorRejectsBadSizes) {
  TestSpan span(8);

  Expect(span.Ranges.Allocate(0).GetError() == Error::InvalidArgument);
  Expect(span.Ranges.Allocate(9).GetError() == Error::OutOfMemory);
  Expect(span.AllocateIndex(8) == 0);
  Expect(span.Ranges.Allocate(1).GetError() == Error::OutOfMemory);
}

TEST(VirtualRangeAllocatorPanicsOnAddressesThatStartNoRange) {
  TestSpan span(16);

  span.AllocateIndex(3);

  ExpectPanic(span.Ranges.Free(PageAt(1)));
  ExpectPanic(span.Ranges.Free(PageAt(5)));
  ExpectPanic(span.Ranges.Free(PageAt(0) + 1));
  ExpectPanic(span.Ranges.Free(PageAt(16)));
  ExpectPanic(span.Ranges.Free(SpanStart - PageSize));
  ExpectPanic(static_cast<void>(span.Ranges.GetRangePageCount(PageAt(2))));

  span.Ranges.Verify();
}

TEST(VirtualRangeAllocatorTellsWhatItContains) {
  TestSpan span(16);

  Expect(span.Ranges.Contains(PageAt(0)));
  Expect(span.Ranges.Contains(PageAt(15) + PageSize - 1));
  Expect(!span.Ranges.Contains(PageAt(16)));
  Expect(!span.Ranges.Contains(SpanStart - 1));
}

TEST(VirtualRangeAllocatorFindsTheRangeHoldingAnAddress) {
  TestSpan span(16);

  span.AllocateIndex(1);
  span.AllocateIndex(3);
  span.AllocateIndex(2);
  span.Ranges.Free(PageAt(0));

  Result<VirtualRange> first = span.Ranges.FindRange(PageAt(3) + 12);
  Result<VirtualRange> second = span.Ranges.FindRange(PageAt(4));

  Expect(first.HasValue());
  Expect(first.GetValue().Start == PageAt(1));
  Expect(first.GetValue().PageCount == 3);
  Expect(second.HasValue());
  Expect(second.GetValue().Start == PageAt(4));
  Expect(second.GetValue().PageCount == 2);
  Expect(span.Ranges.FindRange(PageAt(0)).GetError() == Error::NotFound);
  Expect(span.Ranges.FindRange(PageAt(6)).GetError() == Error::NotFound);
  Expect(span.Ranges.FindRange(PageAt(16)).GetError() == Error::NotFound);
  Expect(span.Ranges.FindRange(SpanStart - 1).GetError() == Error::NotFound);
}

TEST(VirtualRangeAllocatorFindsNothingBeforeInitialize) {
  VirtualRangeAllocator ranges;

  Expect(ranges.FindRange(SpanStart).GetError() == Error::NotFound);
  Expect(!ranges.Contains(SpanStart));
}

TEST(VirtualRangeAllocatorFindsTheNextRange) {
  TestSpan span(200);

  Expect(span.Ranges.FindNextRange(PageAt(0)).HasError());

  // Two ranges next to each other, and one at the very end.
  Assert(span.Ranges.Allocate(1).HasValue());
  Assert(span.Ranges.Allocate(100).HasValue());
  Assert(span.Ranges.Allocate(94).HasValue());
  Assert(span.Ranges.Allocate(5).HasValue());

  span.Ranges.Free(PageAt(101));

  VirtualRange first = span.Ranges.FindNextRange(PageAt(0)).GetValue();
  VirtualRange second = span.Ranges.FindNextRange(PageAt(1)).GetValue();
  VirtualRange third = span.Ranges.FindNextRange(PageAt(101)).GetValue();

  VirtualRange afterMiddle =
    span.Ranges.FindNextRange(PageAt(50)).GetValue();

  Expect(first.Start == PageAt(0) && first.PageCount == 1);
  Expect(second.Start == PageAt(1) && second.PageCount == 100);
  Expect(third.Start == PageAt(195) && third.PageCount == 5);
  Expect(afterMiddle.Start == PageAt(195));
  Expect(span.Ranges.FindNextRange(PageAt(200)).HasError());
}

TEST(VirtualRangeAllocatorHandlesManyRangesInALargeSpan) {
  // As large as a program's part of the addresses on i586, just below 3 GiB.
  constexpr VirtualAddress Start {0x0040'0000};
  constexpr Size SpanPages = 0xBFC0'0000 / PageSize;
  constexpr Size RangeCount = 50000;

  TestSpan span(SpanPages, Start);
  std::vector<VirtualAddress> starts;
  std::mt19937 random(99);
  Size used = 0;

  for (Size index = 0; index < RangeCount; ++index) {
    starts.push_back(span.Ranges.Allocate(2 + index % 3).GetValue());

    used += 2 + index % 3;
  }

  // They fill the span from the start, without gaps.
  Expect(
    span.Ranges.FindRange(starts.back()).GetValue().GetEnd() ==
    Start + used * PageSize
  );

  span.Ranges.Verify();

  // What is left is one piece, up to the end.
  Result<VirtualAddress> rest = span.Ranges.Allocate(SpanPages - used);

  Assert(rest.HasValue());
  Expect(span.Ranges.GetFreePageCount() == 0);
  Expect(
    span.Ranges.FindRange(VirtualAddress(0xBFFF'FFFF)).GetValue().Start ==
    rest.GetValue()
  );

  for (Size index = starts.size() - 1; index > 0; --index) {
    std::swap(starts[index], starts[random() % (index + 1)]);
  }

  for (Size index = 0; index < starts.size(); ++index) {
    span.Ranges.Free(starts[index]);

    if (index % 5000 == 0) {
      span.Ranges.Verify();
    }
  }

  span.Ranges.Free(rest.GetValue());
  span.Ranges.Verify();

  Expect(span.Ranges.GetFreePageCount() == SpanPages);
  Expect(span.Ranges.Allocate(SpanPages).GetValue() == Start);
}

TEST(VirtualRangeAllocatorFailsCleanlyWithoutMemoryForRecords) {
  TestSpan span(100'000);
  Size allocated = 1;

  // Takes the memory for the first slab of records.
  Assert(span.Ranges.Allocate(1).HasValue());

  std::vector<Page*> taken = AllocateEverything(span.Memory.Allocator);
  Result<VirtualAddress> range = span.Ranges.Allocate(1);

  while (range) {
    ++allocated;
    range = span.Ranges.Allocate(1);
  }

  Expect(range.GetError() == Error::OutOfMemory);
  Expect(span.Ranges.GetFreePageCount() == 100'000 - allocated);

  span.Ranges.Verify();

  // A freed record can be used again.
  span.Ranges.Free(PageAt(0));

  Expect(span.AllocateIndex(1) == 0);

  FreeAll(span.Memory.Allocator, taken);

  Expect(span.Ranges.Allocate(1).HasValue());
}

TEST(VirtualRangeAllocatorKnowsWhenItIsBusy) {
  static const VirtualRangeAllocator* ranges = nullptr;
  static bool wasBusy = false;

  // The cache makes its first records in the middle of an allocation.
  TestSpan span(16, SpanStart, [](void*) {
    wasBusy = ranges->IsBusy();
  });

  ranges = &span.Ranges;

  Expect(!span.Ranges.IsBusy());

  span.AllocateIndex(1);

  Expect(wasBusy);
  Expect(!span.Ranges.IsBusy());
}

TEST(VirtualRangeAllocatorPanicsIfTheRecordsDoNotFit) {
  TestSpan span(16);
  SlabCache cache;
  VirtualRangeAllocator ranges;

  cache.Initialize(
    {
      .Name = "Too small",
      .ObjectSize = VirtualRangeAllocator::RecordSize / 2
    },
    span.Memory.Cache
  );

  ExpectPanic(ranges.Initialize(SpanStart, 16, cache));
  ExpectPanic(ranges.Initialize(SpanStart + 1, 16, span.RecordCache));
}

TEST(VirtualRangeAllocatorMatchesAModelUnderRandomUse) {
  constexpr Size PageCount = 300;

  TestSpan span(PageCount);
  std::vector<int> owner(PageCount, -1);
  std::vector<Size> starts;
  std::mt19937 random(1234);

  for (int step = 0; step < 5000; ++step) {
    if (starts.empty() || random() % 3 != 0) {
      Size pageCount = 1 + random() % 12;
      Result<VirtualAddress> range = span.Ranges.Allocate(pageCount);
      Size modelStart = PageCount;

      // First fit in the model.
      for (Size start = 0; start + pageCount <= PageCount; ++start) {
        Size free = 0;

        while (free < pageCount && owner[start + free] == -1) {
          ++free;
        }

        if (free == pageCount) {
          modelStart = start;

          break;
        }
      }

      if (modelStart == PageCount) {
        Expect(!range.HasValue());
      } else if (!range.HasValue()) {
        Expect(range.HasValue());
      } else {
        Size start = Size(range.GetValue() - SpanStart) / PageSize;

        Expect(start == modelStart);

        for (Size index = 0; index < pageCount; ++index) {
          owner[start + index] = step;
        }

        starts.push_back(start);
      }
    } else {
      Size pick = random() % starts.size();
      Size start = starts[pick];
      int rangeOwner = owner[start];
      Size modelCount = 0;

      while (
        start + modelCount < PageCount &&
        owner[start + modelCount] == rangeOwner
      ) {
        owner[start + modelCount] = -1;
        ++modelCount;
      }

      Expect(span.Ranges.Free(PageAt(start)) == modelCount);

      starts[pick] = starts.back();
      starts.pop_back();
    }

    // Look up a random page in both.
    Size page = random() % PageCount;
    Result<VirtualRange> found = span.Ranges.FindRange(PageAt(page));

    if (owner[page] == -1) {
      Expect(!found.HasValue());
    } else if (!found.HasValue()) {
      Expect(found.HasValue());
    } else {
      Size start = page;
      Size end = page + 1;

      while (start > 0 && owner[start - 1] == owner[page]) {
        --start;
      }

      while (end < PageCount && owner[end] == owner[page]) {
        ++end;
      }

      Expect(found.GetValue().Start == PageAt(start));
      Expect(found.GetValue().PageCount == end - start);
    }

    span.Ranges.Verify();
  }
}

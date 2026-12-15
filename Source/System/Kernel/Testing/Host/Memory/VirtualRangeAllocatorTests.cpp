/**
 * @file System/Kernel/Testing/Host/Memory/VirtualRangeAllocatorTests.cpp
 * @brief Implements tests for the @ref Kernel::VirtualRangeAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <random>
#include <vector>

#include <Memory/VirtualRangeAllocator.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  /**
   * @brief Where the test spans start; never touched, only counted.
   */
  constexpr VirtualAddress SpanStart {0x4000'0000};

  /**
   * @brief A @ref Kernel::VirtualRangeAllocator with its own bitmap storage.
   */
  struct TestSpan {
      /**
       * @brief Storage for the allocator's bitmaps.
       */
      std::vector<UInt32> Bitmaps;

      /**
       * @brief The allocator under test.
       */
      VirtualRangeAllocator Ranges;

      /**
       * @brief Starts a span of `pageCount` free pages at @ref SpanStart.
       * @param pageCount The number of pages in the span.
       */
      explicit TestSpan(Size pageCount)
        : Bitmaps(2 * VirtualRangeAllocator::GetBitmapWordCount(pageCount)) {
        Ranges.Initialize(SpanStart, pageCount, Bitmaps.data());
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

TEST(VirtualRangeAllocatorSkipsFullWords) {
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

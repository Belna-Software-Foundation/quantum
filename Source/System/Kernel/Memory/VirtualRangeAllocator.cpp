/**
 * @file System/Kernel/Memory/VirtualRangeAllocator.cpp
 * @brief Implements the allocator that hands out ranges of whole pages from a
 *        span of virtual addresses.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/VirtualRangeAllocator.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  void VirtualRangeAllocator::Initialize(
    VirtualAddress start,
    Size pageCount,
    UInt32* bitmaps
  ) {
    Size words = GetBitmapWordCount(pageCount);

    if (!start.IsAligned(PageSize)) {
      Panic("VirtualRangeAllocator: the span is not page-aligned");
    } else {
      Start = start;
      PageCount = pageCount;
      Used = Bitmap(bitmaps);
      Ends = Bitmap(bitmaps + words);
      FreePageCount = pageCount;

      Used.ClearAll(pageCount);
      Ends.ClearAll(pageCount);
    }
  }

  Result<VirtualAddress> VirtualRangeAllocator::Allocate(Size pageCount) {
    SpinlockGuard guard(Lock);
    Size page = 0;
    Size run = 0;

    if (pageCount == 0) {
      return Result<VirtualAddress>::Failure(Error::InvalidArgument);
    } else if (pageCount > FreePageCount) {
      return Result<VirtualAddress>::Failure(Error::OutOfMemory);
    } else {
      while (page < PageCount) {
        // Skip words whose pages are all in use.
        if (page % Bitmap::BitsPerWord == 0 && Used.IsWordFull(page)) {
          page += Bitmap::BitsPerWord;
          run = 0;
        } else if (Used.IsSet(page)) {
          ++page;
          run = 0;
        } else if (++run < pageCount) {
          ++page;
        } else {
          Size first = page + 1 - pageCount;

          for (Size index = first; index <= page; ++index) {
            Used.Set(index);
          }

          Ends.Set(page);
          FreePageCount -= pageCount;

          return Result<VirtualAddress>::Success(Start + first * PageSize);
        }
      }

      return Result<VirtualAddress>::Failure(Error::OutOfMemory);
    }
  }

  Size VirtualRangeAllocator::Free(VirtualAddress start) {
    SpinlockGuard guard(Lock);
    Size first = IndexOfRangeStart(start);
    Size count = CountRangePages(first);

    for (Size index = first; index < first + count; ++index) {
      Used.Clear(index);
    }

    Ends.Clear(first + count - 1);
    FreePageCount += count;

    return count;
  }

  Size VirtualRangeAllocator::GetRangePageCount(VirtualAddress start) const {
    SpinlockGuard guard(Lock);

    return CountRangePages(IndexOfRangeStart(start));
  }

  Result<VirtualRange> VirtualRangeAllocator::FindRange(
    VirtualAddress address
  ) const {
    if (!Contains(address)) {
      return Result<VirtualRange>::Failure(Error::NotFound);
    } else {
      Size first = Size(address - Start) / PageSize;

      if (!Used.IsSet(first)) {
        return Result<VirtualRange>::Failure(Error::NotFound);
      } else {
        // Walk back to the page after a free page or after another range's
        // end.
        while (
          first > 0 &&
          Used.IsSet(first - 1) &&
          !Ends.IsSet(first - 1)
        ) {
          --first;
        }

        VirtualRange range {
          .Start = Start + first * PageSize,
          .PageCount = CountRangePages(first)
        };

        return Result<VirtualRange>::Success(range);
      }
    }
  }

  bool VirtualRangeAllocator::Contains(VirtualAddress address) const {
    return Start <= address && Size(address - Start) / PageSize < PageCount;
  }

  Size VirtualRangeAllocator::GetFreePageCount() const {
    SpinlockGuard guard(Lock);

    return FreePageCount;
  }

  void VirtualRangeAllocator::Verify() const {
    SpinlockGuard guard(Lock);
    Size freePages = 0;

    for (Size page = 0; page < PageCount; ++page) {
      bool used = Used.IsSet(page);
      bool end = Ends.IsSet(page);

      if (end && !used) {
        Panic("VirtualRangeAllocator::Verify: a range ends on a free page");
      } else if (
        used &&
        !end && (
          page + 1 == PageCount || !Used.IsSet(page + 1)
        )
      ) {
        Panic("VirtualRangeAllocator::Verify: a range has no end");
      } else if (!used) {
        ++freePages;
      }
    }

    if (freePages != FreePageCount) {
      Panic("VirtualRangeAllocator::Verify: the free page count is wrong");
    }
  }

  Size VirtualRangeAllocator::IndexOfRangeStart(VirtualAddress start) const {
    if (!Contains(start) || !start.IsAligned(PageSize)) {
      Panic("VirtualRangeAllocator: the address is not a page of the span");
    } else {
      Size page = Size(start - Start) / PageSize;

      // A range starts after a free page or after the end of another range.
      if (
        !Used.IsSet(page) || (
          page > 0 && Used.IsSet(page - 1) && !Ends.IsSet(page - 1)
        )
      ) {
        Panic("VirtualRangeAllocator: the address does not start a range");
      } else {
        return page;
      }
    }
  }

  Size VirtualRangeAllocator::CountRangePages(Size first) const {
    Size last = first;

    while (!Ends.IsSet(last)) {
      ++last;
    }

    return last - first + 1;
  }
}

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
      Used = bitmaps;
      Ends = bitmaps + words;
      FreePageCount = pageCount;

      for (Size word = 0; word < 2 * words; ++word) {
        bitmaps[word] = 0;
      }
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
        if (
          page % BitsPerWord == 0 &&
          Used[page / BitsPerWord] == ~UInt32(0)
        ) {
          page += BitsPerWord;
          run = 0;
        } else if (IsSet(Used, page)) {
          ++page;
          run = 0;
        } else if (++run < pageCount) {
          ++page;
        } else {
          Size first = page + 1 - pageCount;

          for (Size index = first; index <= page; ++index) {
            Assign(Used, index, true);
          }

          Assign(Ends, page, true);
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
      Assign(Used, index, false);
    }

    Assign(Ends, first + count - 1, false);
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

      if (!IsSet(Used, first)) {
        return Result<VirtualRange>::Failure(Error::NotFound);
      } else {
        // Walk back to the page after a free page or after another range's
        // end.
        while (
          first > 0 &&
          IsSet(Used, first - 1) &&
          !IsSet(Ends, first - 1)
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
      bool used = IsSet(Used, page);
      bool end = IsSet(Ends, page);

      if (end && !used) {
        Panic("VirtualRangeAllocator::Verify: a range ends on a free page");
      } else if (
        used &&
        !end && (
          page + 1 == PageCount || !IsSet(Used, page + 1)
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
        !IsSet(Used, page) || (
          page > 0 && IsSet(Used, page - 1) && !IsSet(Ends, page - 1)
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

    while (!IsSet(Ends, last)) {
      ++last;
    }

    return last - first + 1;
  }

  bool VirtualRangeAllocator::IsSet(const UInt32* bitmap, Size page) {
    UInt32 bit = UInt32(1) << (page % BitsPerWord);

    return (bitmap[page / BitsPerWord] & bit) != 0;
  }

  void VirtualRangeAllocator::Assign(UInt32* bitmap, Size page, bool value) {
    UInt32 bit = UInt32(1) << (page % BitsPerWord);

    if (value) {
      bitmap[page / BitsPerWord] |= bit;
    } else {
      bitmap[page / BitsPerWord] &= ~bit;
    }
  }
}

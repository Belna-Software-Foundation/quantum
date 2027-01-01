/**
 * @file System/Kernel/Memory/VirtualRangeAllocator.cpp
 * @brief Implements the allocator that hands out ranges of whole pages from a
 *        span of virtual addresses.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/VirtualRangeAllocator.hpp>
#include <New.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Counts the pages between two addresses.
     * @param start The lower address.
     * @param end The higher address.
     * @return The number of pages.
     */
    Size CountPages(VirtualAddress start, VirtualAddress end) {
      return Size(end - start) / PageSize;
    }
  }

  Size VirtualRangeAllocator::RangeRecord::GetGapBefore() const {
    return Left == nullptr ? 0 : CountPages(Left->LastEnd, Range.Start);
  }

  Size VirtualRangeAllocator::RangeRecord::GetGapAfter() const {
    return Right == nullptr
      ? 0
      : CountPages(Range.GetEnd(), Right->FirstStart);
  }

  void VirtualRangeAllocator::RangeRecord::Update() {
    Size gaps[] = {
      Left == nullptr ? 0 : Left->LargestGap,
      GetGapBefore(),
      GetGapAfter(),
      Right == nullptr ? 0 : Right->LargestGap
    };

    FirstStart = Left == nullptr ? Range.Start : Left->FirstStart;
    LastEnd = Right == nullptr ? Range.GetEnd() : Right->LastEnd;
    LargestGap = 0;

    for (Size gap : gaps) {
      LargestGap = gap > LargestGap ? gap : LargestGap;
    }
  }

  void VirtualRangeAllocator::Initialize(
    VirtualAddress start,
    Size pageCount,
    SlabCache& recordCache
  ) {
    if (!start.IsAligned(PageSize)) {
      Panic("VirtualRangeAllocator: the span is not page-aligned");
    } else if (recordCache.GetObjectSize() < RecordSize) {
      Panic("VirtualRangeAllocator: the records do not fit in the cache");
    } else {
      Start = start;
      PageCount = pageCount;
      FreePageCount = pageCount;
      RecordCache = &recordCache;
    }
  }

  Result<VirtualAddress> VirtualRangeAllocator::Allocate(Size pageCount) {
    SpinlockGuard guard(Lock);

    if (pageCount == 0) {
      return Result<VirtualAddress>::Failure(Error::InvalidArgument);
    } else {
      Result<VirtualAddress> gap = FindGap(pageCount);

      if (gap) {
        void* memory = RecordCache->Allocate();

        if (memory == nullptr) {
          return Result<VirtualAddress>::Failure(Error::OutOfMemory);
        } else {
          auto* record = new (memory) RangeRecord;

          record->Range = {
            .Start = gap.GetValue(),
            .PageCount = pageCount
          };

          Records.Add(*record);

          FreePageCount -= pageCount;
        }
      }

      return gap;
    }
  }

  Size VirtualRangeAllocator::Free(VirtualAddress start) {
    SpinlockGuard guard(Lock);
    RangeRecord& record = GetRecord(start);
    Size pageCount = record.Range.PageCount;

    Records.Remove(record);
    RecordCache->Free(&record);

    FreePageCount += pageCount;

    return pageCount;
  }

  Size VirtualRangeAllocator::GetRangePageCount(VirtualAddress start) const {
    SpinlockGuard guard(Lock);

    return GetRecord(start).Range.PageCount;
  }

  Result<VirtualRange> VirtualRangeAllocator::FindRange(
    VirtualAddress address
  ) const {
    SpinlockGuard guard(Lock);
    const RangeRecord* record = FindRecord(address);

    if (record == nullptr || record->Range.GetEnd() <= address) {
      return Result<VirtualRange>::Failure(Error::NotFound);
    } else {
      return Result<VirtualRange>::Success(record->Range);
    }
  }

  Result<VirtualRange> VirtualRangeAllocator::FindNextRange(
    VirtualAddress address
  ) const {
    SpinlockGuard guard(Lock);
    const RangeRecord* record = FindRecord(address);

    if (record == nullptr) {
      record = Records.GetFirst();
    } else if (record->Range.Start != address) {
      record = Records.GetNext(*record);
    }

    return record == nullptr
      ? Result<VirtualRange>::Failure(Error::NotFound)
      : Result<VirtualRange>::Success(record->Range);
  }

  bool VirtualRangeAllocator::Contains(VirtualAddress address) const {
    return Start <= address && CountPages(Start, address) < PageCount;
  }

  Size VirtualRangeAllocator::GetFreePageCount() const {
    SpinlockGuard guard(Lock);

    return FreePageCount;
  }

  void VirtualRangeAllocator::Verify() const {
    SpinlockGuard guard(Lock);

    if (!Records.IsValid()) {
      Panic("VirtualRangeAllocator::Verify: the tree of records is damaged");
    } else {
      VirtualAddress previousEnd = Start;
      Size usedPages = 0;

      for (
        const RangeRecord* record = Records.GetFirst();
        record != nullptr;
        record = Records.GetNext(*record)
      ) {
        RangeRecord expected = *record;

        expected.Update();

        if (
          record->Range.PageCount == 0 ||
          !record->Range.Start.IsAligned(PageSize) ||
          !Contains(record->Range.GetEnd() - 1)
        ) {
          Panic("VirtualRangeAllocator::Verify: a range is not in the span");
        } else if (record->Range.Start < previousEnd) {
          Panic("VirtualRangeAllocator::Verify: two ranges overlap");
        } else if (
          record->FirstStart != expected.FirstStart ||
          record->LastEnd != expected.LastEnd ||
          record->LargestGap != expected.LargestGap
        ) {
          Panic("VirtualRangeAllocator::Verify: a record's summary is wrong");
        } else {
          previousEnd = record->Range.GetEnd();
          usedPages += record->Range.PageCount;
        }
      }

      if (usedPages + FreePageCount != PageCount) {
        Panic("VirtualRangeAllocator::Verify: the free page count is wrong");
      }
    }
  }

  Result<VirtualAddress> VirtualRangeAllocator::FindGap(Size pageCount) const {
    const RangeRecord* record = Records.GetRoot();

    // The gaps at the ends of the span are not between two ranges, so no
    // record counts them.
    if (
      record == nullptr ||
      CountPages(Start, record->FirstStart) >= pageCount
    ) {
      return pageCount <= FreePageCount
        ? Result<VirtualAddress>::Success(Start)
        : Result<VirtualAddress>::Failure(Error::OutOfMemory);
    } else if (record->LargestGap < pageCount) {
      Size usedEnd = CountPages(Start, record->LastEnd);

      return pageCount <= PageCount - usedEnd
        ? Result<VirtualAddress>::Success(record->LastEnd)
        : Result<VirtualAddress>::Failure(Error::OutOfMemory);
    } else {
      // Go down to the lowest gap that is large enough. The summaries promise
      // that there is one below each record on the way.
      while (true) {
        if (record->Left != nullptr && record->Left->LargestGap >= pageCount) {
          record = record->Left;
        } else if (record->GetGapBefore() >= pageCount) {
          return Result<VirtualAddress>::Success(record->Left->LastEnd);
        } else if (record->GetGapAfter() >= pageCount) {
          return Result<VirtualAddress>::Success(record->Range.GetEnd());
        } else {
          record = record->Right;
        }
      }
    }
  }

  VirtualRangeAllocator::RangeRecord* VirtualRangeAllocator::FindRecord(
    VirtualAddress address
  ) const {
    RangeRecord* record = Records.GetRoot();
    RangeRecord* found = nullptr;

    while (record != nullptr) {
      if (address < record->Range.Start) {
        record = record->Left;
      } else {
        found = record;
        record = record->Right;
      }
    }

    return found;
  }

  VirtualRangeAllocator::RangeRecord& VirtualRangeAllocator::GetRecord(
    VirtualAddress start
  ) const {
    RangeRecord* record = FindRecord(start);

    if (record == nullptr || record->Range.Start != start) {
      Panic("VirtualRangeAllocator: the address does not start a range");
    } else {
      return *record;
    }
  }
}

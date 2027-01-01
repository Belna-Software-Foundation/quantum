/**
 * @file System/Kernel/Memory/VirtualRangeAllocator.hpp
 * @brief Declares the allocator that hands out ranges of whole pages from a
 *        span of virtual addresses.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <BalancedTree.hpp>
#include <Memory/SlabCache.hpp>
#include <Memory/Types.hpp>
#include <Result.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief A range of pages in use: where it starts and how long it is.
   */
  struct VirtualRange {
      /**
       * @brief The range's first address.
       */
      VirtualAddress Start;

      /**
       * @brief The number of pages in the range.
       */
      Size PageCount = 0;

      /**
       * @brief Returns where the range ends.
       * @return The first address after the range.
       */
      [[nodiscard]] constexpr VirtualAddress GetEnd() const {
        return Start + PageCount * PageSize;
      }
  };

  /**
   * @brief Hands out ranges of whole pages from a span of virtual addresses.
   * @details
   *   Tracks addresses only; it maps nothing. It keeps one small record for
   *   each range in use, so its cost depends on how many ranges there are, and
   *   not on how large they or the span are.
   *
   *   The records are in a @ref BalancedTree, sorted by address, in which each
   *   one knows the largest gap between the ranges below it. Finding a gap or
   *   an address therefore stays fast with many thousands of ranges. The
   *   lowest gap that is large enough is always used.
   */
  class VirtualRangeAllocator {
    private:
      /**
       * @brief A range in use, and a summary of the ranges below it in the
       *        tree.
       */
      struct RangeRecord {
          /**
           * @brief The record below this one with lower addresses.
           */
          RangeRecord* Left = nullptr;

          /**
           * @brief The record below this one with higher addresses.
           */
          RangeRecord* Right = nullptr;

          /**
           * @brief The record above this one.
           */
          RangeRecord* Parent = nullptr;

          /**
           * @brief The height of the tree from this record down.
           */
          UInt32 Height = 0;

          /**
           * @brief The range.
           */
          VirtualRange Range;

          /**
           * @brief Where the first range starts, of this one and those below.
           */
          VirtualAddress FirstStart;

          /**
           * @brief Where the last range ends, of this one and those below.
           */
          VirtualAddress LastEnd;

          /**
           * @brief The most free pages in a row between @ref FirstStart and
           *        @ref LastEnd.
           */
          Size LargestGap = 0;

          /**
           * @brief Tells whether this range comes before another.
           * @param other The other record.
           * @return `true` if its addresses are lower.
           */
          [[nodiscard]] bool IsBefore(const RangeRecord& other) const {
            return Range.Start < other.Range.Start;
          }

          /**
           * @brief Counts the free pages just before the range.
           * @return The pages between the last range on the left side and this
           *         one, or 0 if there is no left side.
           */
          [[nodiscard]] Size GetGapBefore() const;

          /**
           * @brief Counts the free pages just after the range.
           * @return The pages between this range and the first one on the right
           *         side, or 0 if there is no right side.
           */
          [[nodiscard]] Size GetGapAfter() const;

          /**
           * @brief Computes @ref FirstStart, @ref LastEnd and @ref LargestGap.
           */
          void Update();
      };

    public:
      /**
       * @brief The size of the objects in the cache that @ref Initialize takes.
       */
      static constexpr Size RecordSize = sizeof(RangeRecord);

      /**
       * @brief Starts managing a span, with every page free.
       * @param start The span's first address; page-aligned.
       * @param pageCount The number of pages in the span.
       * @param recordCache
       *   Where the records of the ranges come from: a cache of objects of
       *   @ref RecordSize bytes. It must outlive this object, and other
       *   allocators can use it too.
       */
      void Initialize(
        VirtualAddress start,
        Size pageCount,
        SlabCache& recordCache
      );

      /**
       * @brief Reserves a range of consecutive pages.
       * @param pageCount The number of pages.
       * @return
       *   The range's first address; @ref Error::InvalidArgument if `pageCount`
       *   is 0, @ref Error::OutOfMemory if no free range is that long or there
       *   is no memory for the record.
       */
      [[nodiscard]] Result<VirtualAddress> Allocate(Size pageCount);

      /**
       * @brief Releases a range.
       * @details Panics if `start` is not the start of a range in use.
       * @param start The address @ref Allocate returned.
       * @return The number of pages the range had.
       */
      Size Free(VirtualAddress start);

      /**
       * @brief Returns the length of a range in use.
       * @details Panics if `start` is not the start of a range in use.
       * @param start The address @ref Allocate returned.
       * @return The number of pages in the range.
       */
      [[nodiscard]] Size GetRangePageCount(VirtualAddress start) const;

      /**
       * @brief Finds the range in use that holds an address.
       * @param address Any address.
       * @return The range, or @ref Error::NotFound if the address is outside
       *         the span or on a free page.
       */
      [[nodiscard]] Result<VirtualRange> FindRange(
        VirtualAddress address
      ) const;

      /**
       * @brief Finds the first range in use that starts at an address or after
       *        it.
       * @param address Any address.
       * @return The range, or @ref Error::NotFound if there is none.
       */
      [[nodiscard]] Result<VirtualRange> FindNextRange(
        VirtualAddress address
      ) const;

      /**
       * @brief Tells whether an address is inside the span.
       * @param address The address.
       * @return `true` if it is in the span, in use or not.
       */
      [[nodiscard]] bool Contains(VirtualAddress address) const;

      /**
       * @brief Counts the pages not in use.
       * @return The number of free pages in the span.
       */
      [[nodiscard]] Size GetFreePageCount() const;

      /**
       * @brief Tells whether the records are in use right now.
       * @details For reporting a fault: if it happened in one of the functions
       *          here, calling another would wait forever.
       * @return `true` if one of the functions here is running.
       */
      [[nodiscard]] bool IsBusy() const {
        return Lock.IsLocked();
      }

      /**
       * @brief Checks the records against each other, the span and the free
       *        count; panics on the first inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The span's first address.
       */
      VirtualAddress Start;

      /**
       * @brief The number of pages in the span.
       */
      Size PageCount = 0;

      /**
       * @brief The number of pages not in use.
       */
      Size FreePageCount = 0;

      /**
       * @brief Where the records come from.
       */
      SlabCache* RecordCache = nullptr;

      /**
       * @brief The records of the ranges in use.
       */
      BalancedTree<RangeRecord> Records;

      /**
       * @brief Guards @ref Records and @ref FreePageCount.
       */
      mutable Spinlock Lock;

      /**
       * @brief Finds the lowest gap that is large enough.
       * @details The caller holds @ref Lock.
       * @param pageCount The number of pages needed, at least 1.
       * @return Where the gap starts, or @ref Error::OutOfMemory if there is
       *         none.
       */
      [[nodiscard]] Result<VirtualAddress> FindGap(Size pageCount) const;

      /**
       * @brief Finds the record of the last range that starts at an address or
       *        before it.
       * @details The caller holds @ref Lock.
       * @param address The address.
       * @return The record, or `nullptr` if there is none.
       */
      [[nodiscard]] RangeRecord* FindRecord(VirtualAddress address) const;

      /**
       * @brief Returns the record of the range that starts at an address.
       * @details The caller holds @ref Lock. Panics if no range in use starts
       *          there.
       * @param start The range's first address.
       * @return The record.
       */
      [[nodiscard]] RangeRecord& GetRecord(VirtualAddress start) const;
  };
}

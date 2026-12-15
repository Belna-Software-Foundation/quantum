/**
 * @file System/Kernel/Memory/VirtualRangeAllocator.hpp
 * @brief Declares the allocator that hands out ranges of whole pages from a
 *        span of virtual addresses.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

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
  };

  /**
   * @brief Hands out ranges of whole pages from a span of virtual addresses.
   * @details
   *   Tracks addresses only; it maps nothing. Two bitmaps with a bit per page
   *   record which pages are in use and which page ends each range, so
   *   @ref Free needs only the range's start. Allocation is first fit. The
   *   caller provides the bitmaps, so this works before any heap exists.
   */
  class VirtualRangeAllocator {
    public:
      /**
       * @brief Returns how many words each bitmap needs for a span.
       * @param pageCount The number of pages in the span.
       * @return The words in one bitmap. @ref Initialize takes two.
       */
      [[nodiscard]] static constexpr Size GetBitmapWordCount(Size pageCount) {
        return (pageCount + BitsPerWord - 1) / BitsPerWord;
      }

      /**
       * @brief Starts managing a span, with every page free.
       * @param start The span's first address; page-aligned.
       * @param pageCount The number of pages in the span.
       * @param bitmaps Storage for both bitmaps: `2 * GetBitmapWordCount()`
       *                words, which this clears and keeps using.
       */
      void Initialize(VirtualAddress start, Size pageCount, UInt32* bitmaps);

      /**
       * @brief Reserves a range of consecutive pages.
       * @param pageCount The number of pages.
       * @return The range's first address; @ref Error::InvalidArgument if
       *         `pageCount` is 0, @ref Error::OutOfMemory if no free range is
       *         that long.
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
       * @details
       *   Does not take the lock, so it can describe a fault that happened
       *   while the lock was held. The caller must make sure nothing changes
       *   the allocator meanwhile, as when reporting a fatal fault with one
       *   processor running.
       * @param address Any address.
       * @return
       *   The range; @ref Error::NotFound if the address is outside the span or
       *   on a free page.
       */
      [[nodiscard]] Result<VirtualRange> FindRange(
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
       * @brief Checks the bitmaps against the free count; panics on the first
       *        inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The number of bits in a bitmap word.
       */
      static constexpr Size BitsPerWord = 32;

      /**
       * @brief The span's first address.
       */
      VirtualAddress Start;

      /**
       * @brief The number of pages in the span.
       */
      Size PageCount = 0;

      /**
       * @brief One bit per page: set while the page is in a range.
       */
      UInt32* Used = nullptr;

      /**
       * @brief One bit per page: set on the last page of each range.
       */
      UInt32* Ends = nullptr;

      /**
       * @brief The number of pages not in use.
       */
      Size FreePageCount = 0;

      /**
       * @brief Guards the bitmaps and @ref FreePageCount.
       */
      mutable Spinlock Lock;

      /**
       * @brief Returns the index of the page that starts a range in use.
       * @details Panics if `start` is outside the span, not page-aligned, or
       *          not the start of a range in use.
       * @param start The range's first address.
       * @return The index of its first page.
       */
      [[nodiscard]] Size IndexOfRangeStart(VirtualAddress start) const;

      /**
       * @brief Returns the length of the range starting at a page.
       * @details The caller holds @ref Lock, or keeps the bitmaps from changing
       *          some other way (see @ref FindRange).
       * @param first The range's first page.
       * @return The number of pages in the range.
       */
      [[nodiscard]] Size CountRangePages(Size first) const;

      /**
       * @brief Tells whether a bit is set.
       * @param bitmap The bitmap.
       * @param page The page's index.
       * @return `true` if the page's bit is set.
       */
      [[nodiscard]] static bool IsSet(const UInt32* bitmap, Size page);

      /**
       * @brief Sets or clears a bit.
       * @param bitmap The bitmap.
       * @param page The page's index.
       * @param value The new value of the page's bit.
       */
      static void Assign(UInt32* bitmap, Size page, bool value);
  };
}

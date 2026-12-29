/**
 * @file System/Kernel/Memory/Page.hpp
 * @brief Implements the per-frame descriptor kept in the
 *        @ref Kernel::PageFrameDatabase.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/MemoryZone.hpp>

namespace Kernel {
  /**
   * @brief What the kernel knows about one physical page frame.
   * @details There is one @ref Page per frame, in the @ref PageFrameDatabase,
   *          so keep it small: 24 bytes on a 32-bit machine.
   */
  struct Page {
      /**
       * @brief The @ref PageAllocator's view of the frame.
       * @details Written only under the lock of the frame's zone, so the
       *          allocator can inspect any frame there.
       */
      enum class BlockState : UInt8 {
        /**
         * @brief Inside a block, whose first page carries the block's state.
         */
        Interior,

        /**
         * @brief Never handed out: firmware, the kernel image, holes in the
         *        map.
         */
        Reserved,

        /**
         * @brief The first page of a free block in a buddy free list.
         */
        Free,

        /**
         * @brief The first page of a block handed out by the
         *        @ref PageAllocator.
         */
        Allocated,
      };

      /**
       * @brief Bits in @ref Flags.
       * @details Set by whoever owns an allocated page, without the zone lock.
       */
      enum Flag : UInt8 {
        /**
         * @brief Parked in a per-CPU @ref PageCache.
         */
        Cached = 1 << 0,

        /**
         * @brief Part of a slab; @ref Owner is the @ref SlabCache.
         */
        Slab = 1 << 1,
      };

      /**
       * @brief The next page in a list.
       * @details Free-list link while free; reused by the page's owner once
       *          allocated.
       */
      Page* Next = nullptr;

      /**
       * @brief The previous page in a list.
       * @details Free-list link while free; reused by the page's owner once
       *          allocated.
       */
      Page* Previous = nullptr;

      /**
       * @brief Owner-specific: for example the cache a slab page belongs to.
       */
      void* Owner = nullptr;

      /**
       * @brief Users of the page. Shared and copy-on-write pages have several.
       */
      UInt32 ReferenceCount = 0;

      /**
       * @brief Page table entries that map the page.
       */
      UInt32 MapCount = 0;

      /**
       * @brief The @ref PageAllocator's view of the frame.
       */
      BlockState State = BlockState::Interior;

      /**
       * @brief A set of @ref Flag bits.
       */
      UInt8 Flags = 0;

      /**
       * @brief The zone the frame lies in.
       */
      MemoryZone Zone = MemoryZone::DMA;

      /**
       * @brief The block's order (`2^order` pages) while free or allocated as a
       *        block.
       */
      UInt8 Order = 0;

      /**
       * @brief Checks whether the frame is never handed out.
       * @return `true` if @ref State is @ref BlockState::Reserved.
       */
      [[nodiscard]] bool IsReserved() const {
        return State == BlockState::Reserved;
      }

      /**
       * @brief Checks whether the page heads a free block.
       * @return `true` if @ref State is @ref BlockState::Free.
       */
      [[nodiscard]] bool IsFree() const {
        return State == BlockState::Free;
      }

      /**
       * @brief Checks whether the page heads an allocated block.
       * @return `true` if @ref State is @ref BlockState::Allocated.
       */
      [[nodiscard]] bool IsAllocated() const {
        return State == BlockState::Allocated;
      }

      /**
       * @brief Checks whether a flag is set.
       * @param flag The flag to test.
       * @return `true` if `flag` is set in @ref Flags.
       */
      [[nodiscard]] bool Has(Flag flag) const {
        return (Flags & flag) != 0;
      }

      /**
       * @brief Sets a flag.
       * @param flag The flag to set.
       */
      void Set(Flag flag) {
        Flags |= flag;
      }

      /**
       * @brief Clears a flag.
       * @param flag The flag to clear.
       */
      void Clear(Flag flag) {
        Flags &= ~flag;
      }
  };

  static_assert(sizeof(void*) != 4 || sizeof(Page) <= 32);
}

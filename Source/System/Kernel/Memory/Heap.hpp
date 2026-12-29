/**
 * @file System/Kernel/Memory/Heap.hpp
 * @brief Declares general-purpose kernel memory: power-of-two slab size
 *        classes, with large requests served as page blocks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Base/Types.hpp>
#include <Memory/PageCache.hpp>
#include <Memory/SlabCache.hpp>

namespace Kernel {
  /**
   * @brief General-purpose kernel memory.
   * @details Requests up to @ref LargestSlabSize bytes come from power-of-two
   *          slab caches; larger ones are whole page blocks.
   */
  class Heap {
    public:
      /**
       * @brief The object size of the smallest size class.
       */
      static constexpr Size SmallestSize = 8;

      /**
       * @brief The largest request served from a slab cache.
       */
      static constexpr Size LargestSlabSize = 2048;

      /**
       * @brief The number of size classes: one per power of two from
       *        @ref SmallestSize to @ref LargestSlabSize.
       */
      static constexpr Size SizeClassCount = 9;

      /**
       * @brief Sets up the magazine cache and the size-class caches.
       * @param pageCache The page cache slabs and large blocks come from.
       */
      void Initialize(PageCache& pageCache);

      /**
       * @brief Allocates a block of memory.
       * @details
       *   The general way to get memory whose size is known only at run time.
       *   The block stays allocated until it is passed to @ref Free. It is
       *   contiguous in physical memory as well as in virtual memory, and its
       *   contents are undefined: initialize it before reading it.
       *
       *   Requests up to @ref LargestSlabSize bytes come from the smallest size
       *   class that fits; larger ones are the smallest page block that fits.
       *   Either way the size is rounded up to a power of two. The largest
       *   possible block is 4 MiB; for more, or when the memory need not be
       *   physically contiguous, use @ref KernelAddressSpace::Allocate.
       * @param bytes
       *   The number of bytes needed. A request for 0 bytes still returns a
       *   block, which must be freed like any other.
       * @return
       *   The first byte of the block, aligned to 8 bytes, or to a page if the
       *   block is larger than @ref LargestSlabSize bytes; `nullptr` if there
       *   is not enough free memory or `bytes` is above 4 MiB. Callers must
       *   check for `nullptr`.
       */
      [[nodiscard]] void* Allocate(Size bytes);

      /**
       * @brief
       *   Returns a block of memory to the heap, so it can be allocated again.
       * @details
       *   The heap finds the block's size itself. The block must not be used
       *   afterwards, and must be freed only once. Panics if the memory is not
       *   in managed memory, belongs to a slab cache other than a size class,
       *   or is not a heap page block; debug builds catch more such mistakes
       *   than release builds.
       * @param memory
       *   The address @ref Allocate returned, not one inside the block; or
       *   `nullptr`, which does nothing.
       */
      void Free(void* memory);

      /**
       * @brief Gives fully free slabs back to the page allocator.
       * @details Reclaims every size class, then the magazine cache.
       * @return The number of pages freed.
       */
      Size Reclaim();

      /**
       * @brief Gets one of the heap's size-class caches.
       * @param index The size class, from `0` (@ref SmallestSize bytes) to
       *              `SizeClassCount - 1` (@ref LargestSlabSize bytes).
       * @return The size class's slab cache.
       */
      [[nodiscard]] const SlabCache& GetSizeClass(Size index) const {
        return SizeClasses[index];
      }

      /**
       * @brief Checks the magazine cache and every size class; panics on the
       *        first inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief The page cache slabs and large blocks come from.
       */
      PageCache* Pages = nullptr;

      /**
       * @brief The cache the size classes allocate their magazines from.
       */
      SlabCache Magazines;

      /**
       * @brief One slab cache per size class, smallest first.
       */
      SlabCache SizeClasses[SizeClassCount];
  };

  /**
   * @brief The kernel heap, which `operator new` also allocates from.
   * @details Not usable until @ref InitializeMemory has run.
   */
  extern Heap KernelHeap;
}

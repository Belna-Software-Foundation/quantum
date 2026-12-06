/**
 * @file System/Kernel/Memory/Heap.hpp
 * @brief General-purpose kernel memory: power-of-two slab size classes, with
 *        large requests served as page blocks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/PageCache.hpp>
#include <Memory/SlabCache.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief General-purpose kernel memory.
   * @details Requests up to `LargestSlabSize` bytes come from power-of-two
   *          slab caches; larger ones are whole page blocks.
   */
  class Heap {
    public:
      /** @brief The object size of the smallest size class. */
      static constexpr Size SmallestSize = 8;

      /** @brief The largest request served from a slab cache. */
      static constexpr Size LargestSlabSize = 2048;

      /**
       * @brief The number of size classes: one per power of two from
       *        `SmallestSize` to `LargestSlabSize`.
       */
      static constexpr Size SizeClassCount = 9;

      /**
       * @brief Sets up the magazine cache and the size-class caches.
       * @param pageCache The page cache slabs and large blocks come from.
       */
      void Initialize(PageCache& pageCache);

      /**
       * @brief Allocates general-purpose memory.
       * @details Requests up to `LargestSlabSize` bytes come from the
       *          smallest size class that fits; larger ones are the smallest
       *          page block that fits.
       * @param bytes The number of bytes needed.
       * @return At least `bytes` of memory, aligned to 8 (to a page when
       *         large), or `nullptr` when out of memory or the request
       *         exceeds the largest page block.
       */
      [[nodiscard]] void* Allocate(Size bytes);

      /**
       * @brief Frees memory from `Allocate`. `nullptr` is ignored.
       * @details Panics if the memory is not in managed memory, belongs to a
       *          slab cache other than a size class, or is not a heap page
       *          block.
       * @param memory The memory to free, or `nullptr`.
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
       * @param index The size class, from `0` (`SmallestSize` bytes) to
       *              `SizeClassCount - 1` (`LargestSlabSize` bytes).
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
      /** @brief The page cache slabs and large blocks come from. */
      PageCache* Pages = nullptr;

      /** @brief The cache the size classes allocate their magazines from. */
      SlabCache Magazines;

      /** @brief One slab cache per size class, smallest first. */
      SlabCache SizeClasses[SizeClassCount];
  };

  /**
   * @brief Gets the heap behind `AllocateMemory`, `FreeMemory` and
   *        `operator new`.
   * @return The kernel heap.
   */
  [[nodiscard]] Heap& GetKernelHeap();

  /**
   * @brief The kernel's `kmalloc`: allocates from the kernel heap.
   * @param bytes The number of bytes needed.
   * @return The memory, or `nullptr` when out of memory (see `Heap::Allocate`).
   */
  [[nodiscard]] void* AllocateMemory(Size bytes);

  /**
   * @brief The kernel's `kfree`: frees memory to the kernel heap.
   * @param memory Memory from `AllocateMemory`, or `nullptr`.
   */
  void FreeMemory(void* memory);
}

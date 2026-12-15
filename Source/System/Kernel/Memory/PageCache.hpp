/**
 * @file System/Kernel/Memory/PageCache.hpp
 * @brief Declares the per-CPU caches of free single pages in front of the
 *        @ref Kernel::PageAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#pragma once

#include <Memory/MemoryZone.hpp>
#include <Memory/Page.hpp>
#include <Memory/PageAllocator.hpp>
#include <PerCPU.hpp>
#include <Sync/Spinlock.hpp>
#include <Types.hpp>

namespace Kernel {
  /**
   * @brief
   *   Per-CPU caches of free single pages in front of the @ref PageAllocator.
   * @details
   *   The common allocation takes no zone lock. Each CPU keeps a short stack
   *   per zone, refilled from and returned to the allocator in batches. Cached
   *   pages stay @ref Page::BlockState::Allocated in the @ref PageAllocator's
   *   view and carry @ref Page::Cached.
   */
  class PageCache {
    public:
      /**
       * @brief Pages moved between a CPU's stack and the allocator at once.
       */
      static constexpr Size BatchSize = 16;

      /**
       * @brief A CPU's stack for one zone never holds more than this.
       */
      static constexpr Size HighWatermark = 64;

      /**
       * @brief Attaches the cache to the allocator it draws pages from.
       * @param allocator The allocator that backs the cache.
       */
      void Initialize(PageAllocator& allocator);

      /**
       * @brief Returns the allocator that backs the cache.
       * @return The allocator passed to @ref Initialize.
       */
      [[nodiscard]] PageAllocator& GetAllocator() const {
        return *Allocator;
      }

      /**
       * @brief
       *   Allocates one page, preferring `highestZone`, falling back to lower
       *   zones like @ref PageAllocator::AllocatePages.
       * @details
       *   Pops from the current CPU's stack for `highestZone`, refilling it
       *   with a batch from the allocator when empty. If `highestZone` itself
       *   has no free pages, asks the allocator directly (which may fall back),
       *   and if that fails, drains every CPU's cache and tries once more.
       * @param highestZone The highest zone the page may come from.
       * @return
       *   The page, with a reference count of 1, or `nullptr` when out of
       *   memory.
       */
      [[nodiscard]] Page* AllocatePage(
        MemoryZone highestZone = MemoryZone::Normal
      );

      /**
       * @brief
       *   Frees one page from @ref AllocatePage, or an order-0 block from
       *   @ref PageAllocator::AllocatePages.
       * @details
       *   Pushes the page on the current CPU's stack for its zone; if the stack
       *   then exceeds @ref HighWatermark, @ref BatchSize pages go back to the
       *   allocator. Panics if `page` is `nullptr`, is not an allocated order-0
       *   page, or is already cached.
       * @param page The page to free.
       */
      void FreePage(Page* page);

      /**
       * @brief Returns every page cached on `cpu` to the allocator.
       * @param cpu The index of the CPU whose stacks to empty.
       */
      void Drain(UInt32 cpu);

      /**
       * @brief Returns every cached page on every CPU to the allocator.
       */
      void DrainAll();

      /**
       * @brief Counts the pages cached across all CPUs and zones.
       * @return The total number of cached pages.
       */
      [[nodiscard]] Size GetCachedPageCount() const;

      /**
       * @brief Checks every CPU's stacks; panics on the first inconsistency.
       */
      void Verify() const;

    private:
      /**
       * @brief One CPU's stacks.
       * @details Only that CPU uses them, except when another CPU drains them,
       *          so the lock is uncontended in the common case.
       */
      struct CPUPages {
          /**
           * @brief Guards @ref Stacks and @ref Counts.
           */
          mutable Spinlock Lock;

          /**
           * @brief Per-zone stacks of cached pages, linked through
           *        @ref Page::Next.
           */
          Page* Stacks[MemoryZoneCount] = {};

          /**
           * @brief The number of pages on each zone's stack.
           */
          Size Counts[MemoryZoneCount] = {};
      };

      /**
       * @brief The allocator that backs the cache.
       */
      PageAllocator* Allocator = nullptr;

      /**
       * @brief The stacks of each CPU, indexed by CPU index.
       */
      CPUPages CPUs[MaximumCPUCount];

      /**
       * @brief Returns the stacks of the CPU this code is running on.
       *
       * @warning
       *   Safe only while nothing can move this thread to another CPU between
       *   reading the index and taking the lock. Once the scheduler preempts
       *   kernel code, preemption must be disabled around this.
       * @return The current CPU's stacks.
       */
      [[nodiscard]] CPUPages& GetCurrentCPUPages();

      /**
       * @brief Pushes up to @ref BatchSize pages of `zone` from the allocator
       *        onto a CPU's stack.
       * @details Takes from `zone` alone, with no fallback. The caller holds
       *          `cpu.Lock`.
       * @param cpu The stacks to refill.
       * @param zone The zone to refill.
       */
      void Refill(CPUPages& cpu, MemoryZone zone);

      /**
       * @brief Pops up to `count` pages from a CPU's stack for `zone` and frees
       *        them to the allocator, @ref BatchSize pages at a time.
       * @details The caller holds `cpu.Lock`.
       * @param cpu The stacks to flush.
       * @param zone The index of the zone's stack.
       * @param count The most pages to return.
       */
      void Flush(CPUPages& cpu, UInt32 zone, Size count);

      /**
       * @brief Pushes a page onto a CPU's stack for the page's zone.
       * @details Marks the page @ref Page::Cached and sets its reference count
       *          to 0.
       * @param cpu The stacks to push onto.
       * @param page The page to push.
       */
      void Push(CPUPages& cpu, Page& page);

      /**
       * @brief Pops a page from a CPU's stack for a zone.
       * @details Clears the page's @ref Page::Cached flag and sets its
       *          reference count to 1.
       * @param cpu The stacks to pop from.
       * @param zone The index of the zone's stack.
       * @return The page, or `nullptr` if the stack is empty.
       */
      [[nodiscard]] Page* Pop(CPUPages& cpu, UInt32 zone);
  };
}

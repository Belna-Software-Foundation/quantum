/**
 * @file System/Kernel/Memory/PageCache.cpp
 * @brief Implements the per-CPU caches of free single pages in front of the
 *        @ref Kernel::PageAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/PageCache.hpp>
#include <Panic.hpp>
#include <Sync/SpinlockGuard.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Returns a zone's index into per-zone arrays.
     * @param zone The zone.
     * @return The zone's index.
     */
    constexpr UInt32 IndexOf(MemoryZone zone) {
      return static_cast<UInt32>(zone);
    }
  }

  void PageCache::Initialize(PageAllocator& allocator) {
    Allocator = &allocator;
  }

  Page* PageCache::AllocatePage(MemoryZone highestZone) {
    {
      CPUPages& cpu = GetCurrentCPUPages();
      SpinlockGuard guard(cpu.Lock);

      if (cpu.Counts[IndexOf(highestZone)] == 0) {
        Refill(cpu, highestZone);
      }

      if (Page* page = Pop(cpu, IndexOf(highestZone))) {
        return page;
      }
    }

    // The zone itself is empty. Let the allocator fall back to lower zones,
    // and if that fails too, reclaim what other CPUs are holding.
    if (Page* page = Allocator->AllocatePages(0, highestZone)) {
      return page;
    } else {
      DrainAll();

      return Allocator->AllocatePages(0, highestZone);
    }
  }

  void PageCache::FreePage(Page* page) {
    if (page == nullptr) {
      Panic("PageCache::FreePage: the page is null");
    } else if (!page->IsAllocated() || page->Order != 0) {
      Panic("PageCache::FreePage: not an allocated single page");
    } else if (page->Has(Page::Cached)) {
      Panic("PageCache::FreePage: the page is already free (double free?)");
    } else {
      CPUPages& cpu = GetCurrentCPUPages();
      SpinlockGuard guard(cpu.Lock);
      UInt32 zone = IndexOf(page->Zone);

      Push(cpu, *page);

      if (cpu.Counts[zone] > HighWatermark) {
        Flush(cpu, zone, BatchSize);
      }
    }
  }

  void PageCache::Drain(UInt32 cpu) {
    CPUPages& pages = CPUs[cpu];
    SpinlockGuard guard(pages.Lock);

    for (UInt32 zone = 0; zone < MemoryZoneCount; ++zone) {
      Flush(pages, zone, pages.Counts[zone]);
    }
  }

  void PageCache::DrainAll() {
    for (UInt32 cpu = 0; cpu < MaximumCPUCount; ++cpu) {
      Drain(cpu);
    }
  }

  Size PageCache::GetCachedPageCount() const {
    Size total = 0;

    for (const CPUPages& cpu : CPUs) {
      SpinlockGuard guard(cpu.Lock);

      for (Size count : cpu.Counts) {
        total += count;
      }
    }

    return total;
  }

  void PageCache::Verify() const {
    for (const CPUPages& cpu : CPUs) {
      SpinlockGuard guard(cpu.Lock);

      for (UInt32 zone = 0; zone < MemoryZoneCount; ++zone) {
        Size count = 0;

        for (
          const Page* page = cpu.Stacks[zone];
          page != nullptr;
          page = page->Next
        ) {
          if (
            !page->IsAllocated() ||
            !page->Has(Page::Cached) ||
            page->Order != 0
          ) {
            Panic("PageCache::Verify: cached page is not marked as cached");
          } else if (IndexOf(page->Zone) != zone) {
            Panic("PageCache::Verify: page is cached for the wrong zone");
          } else if (++count > HighWatermark) {
            Panic("PageCache::Verify: stack is over its high watermark");
          }
        }

        if (count != cpu.Counts[zone]) {
          Panic("PageCache::Verify: cached page count is wrong");
        }
      }
    }
  }

  PageCache::CPUPages& PageCache::GetCurrentCPUPages() {
    // Safe while nothing can move this thread to another CPU between reading
    // the index and taking the lock. Once the scheduler preempts kernel code,
    // disable preemption around this.
    return CPUs[Arch::GetCurrentCPU().Index];
  }

  void PageCache::Refill(CPUPages& cpu, MemoryZone zone) {
    Page* pages[BatchSize];
    Size count = Allocator->AllocatePageBatch(zone, pages, BatchSize);

    for (Size index = 0; index < count; ++index) {
      Push(cpu, *pages[index]);
    }
  }

  void PageCache::Flush(CPUPages& cpu, UInt32 zone, Size count) {
    Page* pages[BatchSize];

    while (count > 0 && cpu.Counts[zone] > 0) {
      Size batch = 0;

      while (batch < BatchSize && count > 0) {
        Page* page = Pop(cpu, zone);

        if (page == nullptr) {
          break;
        } else {
          pages[batch++] = page;
          --count;
        }
      }

      Allocator->FreePageBatch(pages, batch);
    }
  }

  void PageCache::Push(CPUPages& cpu, Page& page) {
    UInt32 zone = IndexOf(page.Zone);

    page.Set(Page::Cached);
    page.ReferenceCount = 0;
    page.Next = cpu.Stacks[zone];
    cpu.Stacks[zone] = &page;
    ++cpu.Counts[zone];
  }

  Page* PageCache::Pop(CPUPages& cpu, UInt32 zone) {
    Page* page = cpu.Stacks[zone];

    if (page == nullptr) {
      return nullptr;
    } else {
      cpu.Stacks[zone] = page->Next;
      --cpu.Counts[zone];
      page->Next = nullptr;
      page->Clear(Page::Cached);
      page->ReferenceCount = 1;

      return page;
    }
  }
}

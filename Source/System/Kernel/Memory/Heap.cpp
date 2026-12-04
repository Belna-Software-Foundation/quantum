/**
 * @file System/Kernel/Memory/Heap.cpp
 * @brief General-purpose kernel memory: power-of-two slab size classes, with
 *        large requests served as page blocks.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/Heap.hpp>
#include <Panic.hpp>

namespace Kernel {
  namespace {
    /** @brief The name of each size class's slab cache, smallest first. */
    constexpr const char* SizeClassNames[Heap::SizeClassCount] = {
      "Heap 8",
      "Heap 16",
      "Heap 32",
      "Heap 64",
      "Heap 128",
      "Heap 256",
      "Heap 512",
      "Heap 1024",
      "Heap 2048",
    };

    static_assert(
      Heap::SmallestSize << (Heap::SizeClassCount - 1) == Heap::LargestSlabSize
    );

    /**
     * @brief The kernel heap.
     * @details No constructor runs for globals in the kernel, so this must be
     *          constant initialized (the linker script fails the link
     *          otherwise).
     */
    Heap kernelHeap;

    /**
     * @brief Finds the smallest page-block order whose block holds a number
     *        of bytes.
     * @param bytes The number of bytes.
     * @return The smallest order whose block holds `bytes`.
     */
    UInt32 OrderFor(Size bytes) {
      Size pages = (bytes + PageSize - 1) / PageSize;
      UInt32 order = 0;

      while ((Size(1) << order) < pages) {
        ++order;
      }

      return order;
    }
  }

  void Heap::Initialize(PageCache& pageCache) {
    this->Pages = &pageCache;

    Magazines.Initialize(
      {
        .Name = "Heap magazines",
        .ObjectSize = SlabCache::MagazineSize
      },
      pageCache
    );

    for (Size index = 0; index < SizeClassCount; ++index) {
      SizeClasses[index].Initialize(
        {
          .Name = SizeClassNames[index],
          .ObjectSize = SmallestSize << index,
          .Magazines = &Magazines
        },
        pageCache
      );
    }
  }

  void* Heap::Allocate(Size bytes) {
    if (bytes <= LargestSlabSize) {
      Size index = 0;

      while ((SmallestSize << index) < bytes) {
        ++index;
      }

      return SizeClasses[index].Allocate();
    } else {
      UInt32 order = OrderFor(bytes);

      if (order > PageAllocator::MaximumOrder) {
        return nullptr;
      } else {
        Page* page = order == 0
          ? Pages->AllocatePage()
          : Pages->GetAllocator().AllocatePages(order);

        if (page == nullptr) {
          return nullptr;
        } else {
          // Mark the block as a heap allocation, so Free can tell it from a
          // stray pointer.
          page->Owner = this;

          PageFrameNumber frame =
            Pages->GetAllocator().GetDatabase().GetFrame(*page);

          return Arch::PhysicalMemory::ToVirtual(frame.ToAddress())
            .ToPointer<void>();
        }
      }
    }
  }

  void Heap::Free(void* memory) {
    if (memory == nullptr) {
      return;
    } else {
      const PageFrameDatabase& database = Pages->GetAllocator().GetDatabase();
      PhysicalAddress physical =
        Arch::PhysicalMemory::ToPhysical(VirtualAddress::FromPointer(memory));
      PageFrameNumber frame = PageFrameNumber::Containing(physical);

      if (!database.Contains(frame)) {
        Panic("Heap::Free: the memory is not in managed memory");
      } else {
        Page& page = database.GetPage(frame);

        if (page.Has(Page::Slab)) {
          auto* cache = static_cast<SlabCache*>(page.Owner);

          if (cache < SizeClasses || cache >= SizeClasses + SizeClassCount) {
            Panic("Heap::Free: the memory belongs to another slab cache");
          } else {
            cache->Free(memory);
          }
        } else if (
          page.Owner != this ||
          !page.IsAllocated() ||
          !physical.IsAligned(PageSize)
        ) {
          Panic("Heap::Free: the memory was not allocated from the heap");
        } else {
          page.Owner = nullptr;

          if (page.Order == 0) {
            Pages->FreePage(&page);
          } else {
            Pages->GetAllocator().FreePages(&page, page.Order);
          }
        }
      }
    }
  }

  Size Heap::Reclaim() {
    Size pages = 0;

    for (SlabCache& cache : SizeClasses) {
      pages += cache.Reclaim();
    }

    return pages + Magazines.Reclaim();
  }

  void Heap::Verify() const {
    Magazines.Verify();

    for (const SlabCache& cache : SizeClasses) {
      cache.Verify();
    }
  }

  Heap& GetKernelHeap() {
    return kernelHeap;
  }

  void* AllocateMemory(Size bytes) {
    return kernelHeap.Allocate(bytes);
  }

  void FreeMemory(void* memory) {
    kernelHeap.Free(memory);
  }
}

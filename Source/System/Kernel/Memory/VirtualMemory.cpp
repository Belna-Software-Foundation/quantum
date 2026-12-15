/**
 * @file System/Kernel/Memory/VirtualMemory.cpp
 * @brief Implements the kernel's mapping area: virtually contiguous
 *        allocations, device mappings and temporary mappings of single pages.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/VirtualMemory.hpp>
#include <Panic.hpp>

namespace Kernel {
  namespace {
    /**
     * @brief Returns the number of pages that hold a number of bytes.
     * @details Saturates instead of wrapping for sizes near the top of
     *          @ref Size.
     * @param bytes The number of bytes.
     * @return The number of pages.
     */
    Size PagesFor(Size bytes) {
      return bytes / PageSize + (bytes % PageSize != 0 ? 1 : 0);
    }

    /**
     * @brief Returns the smallest block order that holds a number of pages.
     * @param pageCount The number of pages.
     * @return The order.
     */
    UInt32 OrderFor(Size pageCount) {
      UInt32 order = 0;

      while ((Size(1) << order) < pageCount) {
        ++order;
      }

      return order;
    }
  }

  void VirtualMemory::Initialize(PageCache& pageCache) {
    VirtualAddress start = Arch::MappingArea::GetAreaStart();
    Size pageCount = Size(Arch::MappingArea::GetAreaEnd() - start) / PageSize;
    Size bitmapBytes = 2 *
      VirtualRangeAllocator::GetBitmapWordCount(pageCount) *
      sizeof(UInt32);
    PageAllocator& allocator = pageCache.GetAllocator();

    // The bookkeeping is reached through the direct map, so it must come
    // from below it.
    Page* block = allocator.AllocatePages(
      OrderFor(PagesFor(bitmapBytes)),
      MemoryZone::Normal
    );

    if (block == nullptr) {
      Panic("VirtualMemory: out of memory for the area's bookkeeping");
    } else {
      PhysicalAddress bitmaps = allocator.GetDatabase().GetFrame(
        *block
      ).ToAddress();

      Pages = &pageCache;
      Ranges.Initialize(
        start,
        pageCount,
        Arch::PhysicalMemory::ToVirtual(bitmaps).ToPointer<UInt32>()
      );
    }
  }

  void* VirtualMemory::Allocate(Size bytes) {
    Size pageCount = PagesFor(bytes);
    Result<VirtualAddress> range = Reserve(pageCount);

    if (!range) {
      return nullptr;
    } else {
      const PageFrameDatabase& database = Pages->GetAllocator().GetDatabase();
      VirtualAddress start = range.GetValue();

      for (Size index = 0; index < pageCount; ++index) {
        Page* page = Pages->AllocatePage(MemoryZone::HighMem);

        if (page == nullptr) {
          ReleaseAllocation(start, index);

          return nullptr;
        } else {
          // Marks the frame as ours, so Free and Unmap can tell an
          // allocation from a mapping.
          page->Owner = this;

          Arch::MappingArea::Map(
            start + index * PageSize,
            database.GetFrame(*page).ToAddress()
          );
        }
      }

      return start.ToPointer<void>();
    }
  }

  void VirtualMemory::Free(void* memory) {
    VirtualAddress start = VirtualAddress::FromPointer(memory);

    if (memory == nullptr) {
      return;
    } else {
      Page* first = GetMappedPage(start);

      if (first == nullptr || first->Owner != this) {
        Panic("VirtualMemory::Free: the memory is not from Allocate");
      } else {
        ReleaseAllocation(start, GetMappedPageCount(start));
      }
    }
  }

  void* VirtualMemory::MapDevice(PhysicalAddress address, Size bytes) {
    Size offset = address.GetValue() % PageSize;
    PhysicalAddress base = address.AlignDown(PageSize);

    if (bytes == 0 || bytes > ~Size(0) - offset) {
      return nullptr;
    } else {
      Size pageCount = PagesFor(offset + bytes);
      Result<VirtualAddress> range = Reserve(pageCount);

      if (!range) {
        return nullptr;
      } else {
        VirtualAddress start = range.GetValue();

        for (Size index = 0; index < pageCount; ++index) {
          Arch::MappingArea::Map(
            start + index * PageSize,
            base + index * PageSize,
            {
              .Writable = true,
              .Uncached = true
            }
          );
        }

        return (start + offset).ToPointer<void>();
      }
    }
  }

  void* VirtualMemory::MapPage(Page& page) {
    PageFrameNumber frame = Pages->GetAllocator().GetDatabase().GetFrame(page);

    if (page.Owner == this) {
      Panic("VirtualMemory::MapPage: the page is mapped by Allocate");
    } else if (frame < Arch::PhysicalMemory::GetDirectMapEnd()) {
      return Arch::PhysicalMemory::ToVirtual(frame.ToAddress())
        .ToPointer<void>();
    } else {
      Result<VirtualAddress> range = Reserve(1);

      if (!range) {
        return nullptr;
      } else {
        Arch::MappingArea::Map(range.GetValue(), frame.ToAddress());

        return range.GetValue().ToPointer<void>();
      }
    }
  }

  void VirtualMemory::Unmap(void* memory) {
    VirtualAddress start = VirtualAddress::FromPointer(
      memory
    ).AlignDown(PageSize);

    if (!Ranges.Contains(start)) {
      return;
    } else {
      Size pageCount = GetMappedPageCount(start);
      Page* first = GetMappedPage(start);

      if (first != nullptr && first->Owner == this) {
        Panic("VirtualMemory::Unmap: the memory is from Allocate");
      } else {
        for (Size index = 0; index < pageCount; ++index) {
          Arch::MappingArea::Unmap(start + index * PageSize);
        }

        Ranges.Free(start);
      }
    }
  }

  Size VirtualMemory::GetFreeAreaPageCount() const {
    return Ranges.GetFreePageCount();
  }

  AreaAddress VirtualMemory::DescribeAddress(
    VirtualAddress address
  ) const {
    AreaAddress description;
    Result<VirtualRange> range = Ranges.FindRange(address);

    if (range) {
      VirtualRange found = range.GetValue();
      VirtualAddress guard = found.Start + (found.PageCount - 1) * PageSize;

      description.Kind = guard <= address
        ? AreaAddressKind::GuardPage
        : AreaAddressKind::Mapped;
      description.RangeStart = found.Start;
      description.RangePageCount = found.PageCount - 1;
    } else if (Ranges.Contains(address)) {
      description.Kind = AreaAddressKind::Unused;
    }

    return description;
  }

  void VirtualMemory::Verify() const {
    Ranges.Verify();
  }

  Result<VirtualAddress> VirtualMemory::Reserve(Size pageCount) {
    if (pageCount == 0 || pageCount >= Ranges.GetFreePageCount()) {
      return Result<VirtualAddress>::Failure(
        pageCount == 0 ? Error::InvalidArgument : Error::OutOfMemory
      );
    } else {
      return Ranges.Allocate(pageCount + 1);
    }
  }

  Size VirtualMemory::GetMappedPageCount(VirtualAddress start) const {
    return Ranges.GetRangePageCount(start) - 1;
  }

  void VirtualMemory::ReleaseAllocation(
    VirtualAddress start,
    Size pageCount
  ) {
    for (Size index = 0; index < pageCount; ++index) {
      VirtualAddress address = start + index * PageSize;
      Page* page = GetMappedPage(address);

      if (page == nullptr || page->Owner != this) {
        Panic("VirtualMemory: an allocation maps a foreign page");
      } else {
        Arch::MappingArea::Unmap(address);

        page->Owner = nullptr;

        Pages->FreePage(page);
      }
    }

    Ranges.Free(start);
  }

  Page* VirtualMemory::GetMappedPage(VirtualAddress address) const {
    const PageFrameDatabase& database = Pages->GetAllocator().GetDatabase();
    Result<PhysicalAddress> physical = Arch::MappingArea::Translate(address);

    if (!physical) {
      Panic("VirtualMemory: the address is not mapped");
    } else {
      PageFrameNumber frame = PageFrameNumber::Containing(physical.GetValue());

      return database.Contains(frame)
        ? &database.GetPage(frame)
        : nullptr;
    }
  }
}

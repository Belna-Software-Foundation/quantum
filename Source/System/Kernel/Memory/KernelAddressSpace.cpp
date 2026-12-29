/**
 * @file System/Kernel/Memory/KernelAddressSpace.cpp
 * @brief Implements the kernel's own address space: virtually contiguous
 *        allocations, device mappings and temporary mappings of single pages.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Panic.hpp>

namespace Kernel {
  void KernelAddressSpace::Initialize(PageCache& pageCache) {
    AddressSpace::Initialize(Arch::KernelPageTable, pageCache);
  }

  void* KernelAddressSpace::Allocate(Size bytes) {
    Size pageCount = GetPageCount(bytes);
    Result<VirtualAddress> range = Reserve(pageCount);

    if (!range) {
      return nullptr;
    } else {
      PageCache& pages = GetPageCache();
      VirtualAddress start = range.GetValue();

      for (Size index = 0; index < pageCount; ++index) {
        Page* page = pages.AllocatePage(MemoryZone::HighMem);

        if (page == nullptr) {
          ReleaseAllocation(start, index);

          return nullptr;
        } else {
          // Marks the frame as ours, so Free and Unmap can tell an
          // allocation from a mapping.
          page->Owner = this;

          MapFrame(
            start + index * PageSize,
            pages.GetDatabase().GetAddress(*page)
          );
        }
      }

      return start.ToPointer<void>();
    }
  }

  void KernelAddressSpace::Free(void* memory) {
    VirtualAddress start = VirtualAddress::FromPointer(memory);

    if (memory == nullptr) {
      return;
    } else {
      Page* first = GetMappedPage(start);

      if (first == nullptr || first->Owner != this) {
        Panic("KernelAddressSpace::Free: the memory is not from Allocate");
      } else {
        ReleaseAllocation(start, GetMappedPageCount(start));
      }
    }
  }

  void* KernelAddressSpace::MapDevice(PhysicalAddress address, Size bytes) {
    Size offset = address.GetValue() % PageSize;
    PhysicalAddress base = address.AlignDown(PageSize);

    if (bytes == 0 || bytes > ~Size(0) - offset) {
      return nullptr;
    } else {
      Size pageCount = GetPageCount(offset + bytes);
      Result<VirtualAddress> range = Reserve(pageCount);

      if (!range) {
        return nullptr;
      } else {
        VirtualAddress start = range.GetValue();

        for (Size index = 0; index < pageCount; ++index) {
          MapFrame(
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

  void* KernelAddressSpace::MapPage(Page& page) {
    PageFrameNumber frame = GetPageCache().GetDatabase().GetFrame(page);

    if (page.Owner == this) {
      Panic("KernelAddressSpace::MapPage: the page is mapped by Allocate");
    } else if (frame < Arch::PhysicalMemory::GetDirectMapEnd()) {
      return Arch::PhysicalMemory::ToVirtual(frame.ToAddress())
        .ToPointer<void>();
    } else {
      Result<VirtualAddress> range = Reserve(1);

      if (!range) {
        return nullptr;
      } else {
        MapFrame(range.GetValue(), frame.ToAddress());

        return range.GetValue().ToPointer<void>();
      }
    }
  }

  void KernelAddressSpace::Unmap(void* memory) {
    VirtualAddress start = VirtualAddress::FromPointer(
      memory
    ).AlignDown(PageSize);

    if (!Contains(start)) {
      return;
    } else {
      Size pageCount = GetMappedPageCount(start);
      Page* first = GetMappedPage(start);

      if (first != nullptr && first->Owner == this) {
        Panic("KernelAddressSpace::Unmap: the memory is from Allocate");
      } else {
        for (Size index = 0; index < pageCount; ++index) {
          UnmapFrame(start + index * PageSize);
        }

        Release(start);
      }
    }
  }

  void KernelAddressSpace::ReleaseAllocation(
    VirtualAddress start,
    Size pageCount
  ) {
    for (Size index = 0; index < pageCount; ++index) {
      VirtualAddress address = start + index * PageSize;
      Page* page = GetMappedPage(address);

      if (page == nullptr || page->Owner != this) {
        Panic("KernelAddressSpace: an allocation maps a foreign page");
      } else {
        UnmapFrame(address);

        page->Owner = nullptr;

        GetPageCache().FreePage(page);
      }
    }

    Release(start);
  }
}

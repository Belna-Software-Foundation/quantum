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
#include <Utility.hpp>

namespace Kernel {
  void KernelAddressSpace::Initialize(PageCache& pageCache) {
    RecordCache.Initialize(
      {
        .Name = "Virtual ranges",
        .ObjectSize = VirtualRangeAllocator::RecordSize
      },
      pageCache
    );

    if (
      !AddressSpace::Initialize(Arch::KernelPageTable, pageCache, RecordCache)
    ) {
      Panic("KernelAddressSpace: out of memory for the first record");
    }
  }

  void* KernelAddressSpace::Allocate(Size bytes) {
    Result<VirtualAddress> range = AllocateRange(
      GetPageCount(bytes),
      {},
      [](Page&) {
        return true;
      }
    );

    return range ? range.GetValue().ToPointer<void>() : nullptr;
  }

  void KernelAddressSpace::Free(void* memory) {
    VirtualAddress start = VirtualAddress::FromPointer(memory);

    if (memory == nullptr) {
      return;
    } else {
      Page* first = GetMappedPage(start);

      if (first == nullptr || !Owns(*first)) {
        Panic("KernelAddressSpace::Free: the memory is not from Allocate");
      } else {
        FreeRange(start, GetMappedPageCount(start));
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

    if (Owns(page)) {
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

      if (first != nullptr && Owns(*first)) {
        Panic("KernelAddressSpace::Unmap: the memory is from Allocate");
      } else {
        for (Size index = 0; index < pageCount; ++index) {
          UnmapFrame(start + index * PageSize);
        }

        Release(start);
      }
    }
  }

  bool KernelAddressSpace::ClearPage(Page& page) {
    void* memory = MapPage(page);

    if (memory == nullptr) {
      return false;
    } else {
      ClearMemory(memory, PageSize);
      Unmap(memory);

      return true;
    }
  }
}

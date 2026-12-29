/**
 * @file System/Kernel/Memory/AddressSpace.cpp
 * @brief Implements the base of every address space: a range of virtual
 *        addresses, a record of which parts are in use, and the page tables
 *        that map them.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch.hpp>
#include <Memory/AddressSpace.hpp>
#include <Panic.hpp>

namespace Kernel {
  Size AddressSpace::GetFreePageCount() const {
    return Ranges.GetFreePageCount();
  }

  AddressDescription AddressSpace::DescribeAddress(
    VirtualAddress address
  ) const {
    AddressDescription description;
    Result<VirtualRange> range = Ranges.FindRange(address);

    if (range) {
      VirtualRange found = range.GetValue();
      VirtualAddress guard = found.Start + (found.PageCount - 1) * PageSize;

      description.Kind = guard <= address
        ? AddressKind::GuardPage
        : AddressKind::Mapped;
      description.RangeStart = found.Start;
      description.RangePageCount = found.PageCount - 1;
    } else if (Ranges.Contains(address)) {
      description.Kind = AddressKind::Unused;
    }

    return description;
  }

  void AddressSpace::Verify() const {
    Ranges.Verify();
  }

  void AddressSpace::Initialize(Arch::PageTable& table, PageCache& pageCache) {
    VirtualAddress start = table.GetStart();
    Size pageCount = Size(table.GetEnd() - start) / PageSize;
    Size bitmapBytes = 2 *
      VirtualRangeAllocator::GetBitmapWordCount(pageCount) *
      sizeof(UInt32);
    PageAllocator& allocator = pageCache.GetAllocator();

    // The bookkeeping is reached through the direct map, so it must come
    // from below it.
    Page* block = allocator.AllocatePages(
      PageAllocator::GetOrder(GetPageCount(bitmapBytes)),
      MemoryZone::Normal
    );

    if (block == nullptr) {
      Panic("AddressSpace: out of memory for the bookkeeping");
    } else {
      PhysicalAddress bitmaps = allocator.GetDatabase().GetAddress(*block);

      Table = &table;
      Pages = &pageCache;
      Ranges.Initialize(
        start,
        pageCount,
        Arch::PhysicalMemory::ToVirtual(bitmaps).ToPointer<UInt32>()
      );
    }
  }

  Result<VirtualAddress> AddressSpace::Reserve(Size pageCount) {
    if (pageCount == 0 || pageCount >= Ranges.GetFreePageCount()) {
      return Result<VirtualAddress>::Failure(
        pageCount == 0 ? Error::InvalidArgument : Error::OutOfMemory
      );
    } else {
      return Ranges.Allocate(pageCount + 1);
    }
  }

  void AddressSpace::Release(VirtualAddress start) {
    Ranges.Free(start);
  }

  bool AddressSpace::Contains(VirtualAddress address) const {
    return Ranges.Contains(address);
  }

  Size AddressSpace::GetMappedPageCount(VirtualAddress start) const {
    return Ranges.GetRangePageCount(start) - 1;
  }

  void AddressSpace::MapFrame(
    VirtualAddress address,
    PhysicalAddress frame,
    Arch::MappingOptions options
  ) {
    Table->Map(address, frame, options);
  }

  void AddressSpace::UnmapFrame(VirtualAddress address) {
    Table->Unmap(address);
  }

  Page* AddressSpace::GetMappedPage(VirtualAddress address) const {
    Result<PhysicalAddress> physical = Table->Translate(address);

    if (!physical) {
      Panic("AddressSpace: the address is not mapped");
    } else {
      return Pages->GetDatabase().FindPage(physical.GetValue());
    }
  }
}

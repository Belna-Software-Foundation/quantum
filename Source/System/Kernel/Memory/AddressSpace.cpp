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

    if (!Ranges.Contains(address)) {
      description.Kind = AddressKind::Outside;
    } else if (Ranges.IsBusy()) {
      description.Kind = AddressKind::Unknown;
    } else {
      Result<VirtualRange> range = Ranges.FindRange(address);

      if (!range) {
        description.Kind = AddressKind::Unused;
      } else {
        VirtualRange found = range.GetValue();

        description.Kind = found.GetEnd() - PageSize <= address
          ? AddressKind::GuardPage
          : AddressKind::Mapped;
        description.RangeStart = found.Start;
        description.RangePageCount = found.PageCount - 1;
      }
    }

    return description;
  }

  void AddressSpace::Verify() const {
    Ranges.Verify();
  }

  void AddressSpace::Activate() const {
    Table->Activate();
  }

  Result<void> AddressSpace::Initialize(
    Arch::PageTable& table,
    PageCache& pageCache,
    SlabCache& recordCache
  ) {
    VirtualAddress start = table.GetStart();

    Ranges.Initialize(
      start,
      Size(table.GetEnd() - start) / PageSize,
      recordCache
    );

    // Something else may be mapped just below the address space. Take its
    // first page for good, as the guard page of an empty range.
    Result<VirtualAddress> guard = Ranges.Allocate(1);

    if (!guard) {
      return Result<void>::Failure(guard.GetError());
    } else {
      Table = &table;
      Pages = &pageCache;

      return Result<void>::Success();
    }
  }

  void AddressSpace::Destroy() {
    if (Table != nullptr) {
      // The first page is a guard page only, with nothing mapped.
      VirtualAddress start = Table->GetStart();

      while (
        Result<VirtualRange> found = Ranges.FindNextRange(start + PageSize)
      ) {
        VirtualRange range = found.GetValue();

        FreeRange(range.Start, range.PageCount - 1);
      }

      Release(start);

      Table = nullptr;
    }
  }

  Result<VirtualAddress> AddressSpace::Reserve(Size pageCount) {
    if (pageCount == 0 || pageCount >= Ranges.GetFreePageCount()) {
      return Result<VirtualAddress>::Failure(
        pageCount == 0 ? Error::InvalidArgument : Error::OutOfMemory
      );
    } else {
      Result<VirtualAddress> range = Ranges.Allocate(pageCount + 1);

      if (range) {
        Result<void> prepared = Table->Prepare(range.GetValue(), pageCount);

        if (!prepared) {
          Ranges.Free(range.GetValue());

          return Result<VirtualAddress>::Failure(prepared.GetError());
        }
      }

      return range;
    }
  }

  void AddressSpace::Release(VirtualAddress start) {
    Ranges.Free(start);
  }

  void AddressSpace::FreeRange(VirtualAddress start, Size pageCount) {
    for (Size index = 0; index < pageCount; ++index) {
      VirtualAddress address = start + index * PageSize;
      Page* page = GetMappedPage(address);

      if (page == nullptr || !Owns(*page)) {
        Panic("AddressSpace: an allocation maps a foreign page");
      } else {
        UnmapFrame(address);

        page->Owner = nullptr;

        Pages->FreePage(page);
      }
    }

    Release(start);
  }

  bool AddressSpace::Contains(VirtualAddress address) const {
    return Ranges.Contains(address);
  }

  Result<Size> AddressSpace::FindMappedPageCount(VirtualAddress start) const {
    Result<VirtualRange> range = Ranges.FindRange(start);

    // A range of one page is only the guard page at the start of the address
    // space.
    if (
      !range ||
      range.GetValue().Start != start ||
      range.GetValue().PageCount == 1
    ) {
      return Result<Size>::Failure(Error::NotFound);
    } else {
      return Result<Size>::Success(range.GetValue().PageCount - 1);
    }
  }

  Size AddressSpace::CountMappedBytes(VirtualAddress address) const {
    Result<VirtualRange> range = Ranges.FindRange(address);

    if (!range) {
      return 0;
    } else {
      VirtualAddress guard = range.GetValue().GetEnd() - PageSize;

      return address < guard ? Size(guard - address) : 0;
    }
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

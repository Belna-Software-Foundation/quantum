/**
 * @file System/Kernel/Arch/x86/i586/Memory/PageTable.cpp
 * @brief Implements the page tables of an address space in the i586 format: a
 *        page directory of page tables.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Memory/Layout.hpp>
#include <Arch/x86/i586/Memory/PageDirectory.hpp>
#include <Arch/x86/Memory/PageTable.hpp>
#include <Arch/x86/Memory/Paging.hpp>
#include <Arch/x86/Memory/PhysicalMemory.hpp>
#include <Memory/PageAllocator.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    static_assert(
      MappingAreaStart.GetValue() ==
        KernelVirtualBase.GetValue() + DirectMapSize
    );
    static_assert(MappingAreaStart.IsAligned(LargePageSize));
    static_assert(MappingAreaEnd.IsAligned(LargePageSize));

    /**
     * @brief Returns the page directory of a set of page tables.
     * @param table The page tables.
     * @return The directory's first entry, reached through the direct map.
     */
    PageTableEntry* GetDirectory(const PageTable& table) {
      return PhysicalMemory::ToVirtual(table.GetRootAddress())
        .ToPointer<PageTableEntry>();
    }

    /**
     * @brief Returns the page table entry that maps an address.
     * @details Panics if `address` is outside the range of `table` or
     *          @ref PageTable::Initialize has not run.
     * @param table The page tables.
     * @param address Any address in their range.
     * @return The entry, reached through the direct map.
     */
    PageTableEntry& GetEntry(const PageTable& table, VirtualAddress address) {
      PageTableEntry directoryEntry =
        GetDirectory(table)[DirectoryIndexOf(address)];

      if (!table.Contains(address)) {
        Panic("PageTable: the address is outside the range");
      } else if ((directoryEntry & PagePresent) == 0) {
        Panic("PageTable: used before Initialize");
      } else {
        PhysicalAddress pageTable(directoryEntry & PageAddressMask);

        return PhysicalMemory::ToVirtual(pageTable)
          .ToPointer<PageTableEntry>()[TableIndexOf(address)];
      }
    }
  }

  PageTable KernelPageTable {
    KernelPageDirectory,
    MappingAreaStart,
    MappingAreaEnd
  };

  void PageTable::Initialize(PageAllocator& allocator) {
    PageTableEntry* directory = GetDirectory(*this);

    if ((directory[DirectoryIndexOf(Start)] & PagePresent) != 0) {
      Panic("PageTable::Initialize: called twice");
    } else {
      for (
        Size index = DirectoryIndexOf(Start);
        index < DirectoryIndexOf(End);
        ++index
      ) {
        // Page tables are edited through the direct map, so they must come
        // from below it.
        Page* page = allocator.AllocatePages(0, MemoryZone::Normal);

        if (page == nullptr) {
          Panic("PageTable::Initialize: out of memory for page tables");
        } else {
          PhysicalAddress table = allocator.GetDatabase().GetAddress(*page);
          PageTableEntry* entries = PhysicalMemory::ToVirtual(table)
            .ToPointer<PageTableEntry>();

          for (Size entry = 0; entry < EntriesPerTable; ++entry) {
            entries[entry] = 0;
          }

          // The entry was not present, so no TLB entry needs flushing.
          directory[index] = table.GetValue() | PageWritable | PagePresent;
        }
      }
    }
  }

  void PageTable::Map(
    VirtualAddress address,
    PhysicalAddress physical,
    MappingOptions options
  ) {
    PageTableEntry& entry = GetEntry(*this, address);

    if (!address.IsAligned(PageSize) || !physical.IsAligned(PageSize)) {
      Panic("PageTable::Map: the addresses are not page-aligned");
    } else if ((entry & PagePresent) != 0) {
      Panic("PageTable::Map: the address is already mapped");
    } else {
      PageTableEntry flags = PagePresent;

      if (options.Writable) {
        flags |= PageWritable;
      }

      if (options.Uncached) {
        flags |= PageCacheDisabled | PageWriteThrough;
      }

      // The entry was not present, so no TLB entry needs flushing.
      entry = physical.GetValue() | flags;
    }
  }

  void PageTable::Unmap(VirtualAddress address) {
    PageTableEntry& entry = GetEntry(*this, address);

    if (!address.IsAligned(PageSize)) {
      Panic("PageTable::Unmap: the address is not page-aligned");
    } else if ((entry & PagePresent) == 0) {
      Panic("PageTable::Unmap: the address is not mapped");
    } else {
      entry = 0;

      InvalidatePage(address);
    }
  }

  Result<PhysicalAddress> PageTable::Translate(VirtualAddress address) const {
    PageTableEntry entry = GetEntry(*this, address);

    if ((entry & PagePresent) == 0) {
      return Result<PhysicalAddress>::Failure(Error::NotFound);
    } else {
      PhysicalAddress page(entry & PageAddressMask);

      return Result<PhysicalAddress>::Success(
        page + (address.GetValue() & (PageSize - 1))
      );
    }
  }

  PhysicalAddress PageTable::GetRootAddress() const {
    return PhysicalMemory::ToPhysical(VirtualAddress::FromPointer(Root));
  }

  void PageTable::Activate() const {
    LoadPageDirectory(GetRootAddress());
  }
}

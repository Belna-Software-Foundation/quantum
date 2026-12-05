/**
 * @file System/Kernel/Arch/x86/i586/Memory/KernelMappings.cpp
 * @brief Single-page mappings in the kernel's mapping area, with i586 page
 *        tables.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Layout.hpp>
#include <Arch/x86/i586/Memory/PageDirectory.hpp>
#include <Arch/x86/KernelMappings.hpp>
#include <Arch/x86/Paging.hpp>
#include <Arch/x86/PhysicalMemory.hpp>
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
     * @brief Tells whether an address is in the mapping area.
     * @param address The address.
     * @return `true` if it is in the area.
     */
    bool IsInArea(VirtualAddress address) {
      return MappingAreaStart <= address && address < MappingAreaEnd;
    }

    /**
     * @brief Returns the page table entry that maps an address of the area.
     * @details Panics if `address` is outside the area or `Initialize()` has
     *          not run.
     * @param address Any address in the area.
     * @return The entry, reached through the direct map.
     */
    PageTableEntry& GetEntry(VirtualAddress address) {
      PageTableEntry directoryEntry =
        GetKernelPageDirectory()[DirectoryIndexOf(address)];

      if (!IsInArea(address)) {
        Panic("KernelMappings: the address is outside the mapping area");
      } else if ((directoryEntry & PagePresent) == 0) {
        Panic("KernelMappings: used before Initialize");
      } else {
        PhysicalAddress table(directoryEntry & PageAddressMask);

        return PhysicalMemory::ToVirtual(table)
          .ToPointer<PageTableEntry>()[TableIndexOf(address)];
      }
    }
  }

  void KernelMappings::Initialize(PageAllocator& allocator) {
    PageTableEntry* directory = GetKernelPageDirectory();

    if ((directory[DirectoryIndexOf(MappingAreaStart)] & PagePresent) != 0) {
      Panic("KernelMappings::Initialize: called twice");
    } else {
      for (
        Size index = DirectoryIndexOf(MappingAreaStart);
        index < DirectoryIndexOf(MappingAreaEnd);
        ++index
      ) {
        // Page tables are edited through the direct map, so they must come
        // from below it.
        Page* page = allocator.AllocatePages(0, MemoryZone::Normal);

        if (page == nullptr) {
          Panic("KernelMappings::Initialize: out of memory for page tables");
        } else {
          PhysicalAddress table = allocator.GetDatabase().GetFrame(*page)
            .ToAddress();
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

  VirtualAddress KernelMappings::GetAreaStart() {
    return MappingAreaStart;
  }

  VirtualAddress KernelMappings::GetAreaEnd() {
    return MappingAreaEnd;
  }

  void KernelMappings::Map(
    VirtualAddress address,
    PhysicalAddress physical,
    KernelMappingOptions options
  ) {
    PageTableEntry& entry = GetEntry(address);

    if (!address.IsAligned(PageSize) || !physical.IsAligned(PageSize)) {
      Panic("KernelMappings::Map: the addresses are not page-aligned");
    } else if ((entry & PagePresent) != 0) {
      Panic("KernelMappings::Map: the address is already mapped");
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

  void KernelMappings::Unmap(VirtualAddress address) {
    PageTableEntry& entry = GetEntry(address);

    if (!address.IsAligned(PageSize)) {
      Panic("KernelMappings::Unmap: the address is not page-aligned");
    } else if ((entry & PagePresent) == 0) {
      Panic("KernelMappings::Unmap: the address is not mapped");
    } else {
      entry = 0;

      InvalidatePage(address);
    }
  }

  Result<PhysicalAddress> KernelMappings::Translate(VirtualAddress address) {
    PageTableEntry entry = GetEntry(address);

    if ((entry & PagePresent) == 0) {
      return Result<PhysicalAddress>::Failure(Error::NotFound);
    } else {
      PhysicalAddress page(entry & PageAddressMask);

      return Result<PhysicalAddress>::Success(
        page + (address.GetValue() & (PageSize - 1))
      );
    }
  }
}

/**
 * @file System/Kernel/Arch/x86/i586/Memory/UserPageTable.cpp
 * @brief Implements the page tables of a user address space, for i586: a page
 *        directory of page tables.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Arch/x86/i586/Memory/Layout.hpp>
#include <Arch/x86/i586/Memory/PageDirectory.hpp>
#include <Arch/x86/Memory/Paging.hpp>
#include <Arch/x86/Memory/PhysicalMemory.hpp>
#include <Arch/x86/Memory/UserPageTable.hpp>
#include <Memory/PageAllocator.hpp>
#include <Panic.hpp>

namespace Kernel::Arch::x86 {
  namespace {
    static_assert(UserAreaStart.IsAligned(LargePageSize));
    static_assert(UserAreaEnd.IsAligned(LargePageSize));
    static_assert(UserAreaEnd <= KernelVirtualBase);

    /**
     * @brief Frees a page that holds a table.
     * @param allocator The allocator it came from.
     * @param table The table's physical address.
     */
    void FreeTable(PageAllocator& allocator, PhysicalAddress table) {
      PageFrameNumber frame = PageFrameNumber::Containing(table);

      allocator.FreePages(&allocator.GetDatabase().GetPage(frame), 0);
    }
  }

  UserPageTable::UserPageTable()
    : PageTable(nullptr, UserAreaStart, UserAreaEnd) {}

  UserPageTable::~UserPageTable() {
    if (Root != nullptr) {
      if (GetPageDirectory() == GetRootAddress()) {
        Panic("UserPageTable: destroyed while the processor uses it");
      } else {
        auto* directory = static_cast<PageTableEntry*>(Root);

        for (
          Size index = DirectoryIndexOf(UserAreaStart);
          index < DirectoryIndexOf(UserAreaEnd);
          ++index
        ) {
          if ((directory[index] & PagePresent) != 0) {
            FreeTable(
              *Allocator,
              PhysicalAddress(directory[index] & PageAddressMask)
            );
          }
        }

        FreeTable(*Allocator, GetRootAddress());
      }
    }
  }

  Result<void> UserPageTable::Create(PageAllocator& allocator) {
    if (Root != nullptr) {
      Panic("UserPageTable::Create: called twice");
    } else {
      Page* page = allocator.AllocatePages(0, MemoryZone::Normal);

      if (page == nullptr) {
        return Result<void>::Failure(Error::OutOfMemory);
      } else {
        auto* directory = PhysicalMemory::ToVirtual(
          allocator.GetDatabase().GetAddress(*page)
        ).ToPointer<PageTableEntry>();
        Size kernelStart = DirectoryIndexOf(KernelVirtualBase);

        // The kernel's entries never change after boot, so a copy stays right.
        for (Size index = 0; index < EntriesPerTable; ++index) {
          directory[index] =
            index < kernelStart ? 0 : KernelPageDirectory[index];
        }

        Allocator = &allocator;
        Root = directory;

        return Result<void>::Success();
      }
    }
  }
}

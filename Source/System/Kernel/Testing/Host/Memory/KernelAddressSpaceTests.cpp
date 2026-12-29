/**
 * @file System/Kernel/Testing/Host/Memory/KernelAddressSpaceTests.cpp
 * @brief Implements tests for @ref Kernel::KernelAddressSpace, over the host
 *        fakes of the direct map and the arch page tables.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstring>
#include <vector>

#include <Arch.hpp>
#include <Memory/KernelAddressSpace.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakePageTable.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief A fake machine with the page allocator, page cache and kernel
   *        address space set up, as the kernel brings them up.
   */
  struct KernelSpaceMachine {
      /**
       * @brief The machine's page allocator.
       */
      PageAllocator Allocator;

      /**
       * @brief The page cache in front of @ref Allocator.
       */
      PageCache Cache;

      /**
       * @brief The kernel address space under test.
       */
      KernelAddressSpace Space;

      /**
       * @brief Sets up a PC with the given RAM.
       * @param memoryBytes The total RAM of the machine, in bytes.
       * @param directMapBytes Where the direct map ends, in bytes; RAM above
       *                       it is HighMem. 0 puts all of RAM in the direct
       *                       map.
       */
      explicit KernelSpaceMachine(
        UInt64 memoryBytes,
        UInt64 directMapBytes = 0
      ) {
        BootMemoryMap map = PersonalComputer(memoryBytes);

        if (directMapBytes != 0) {
          SetFakeDirectMapEnd(PageFrameNumber(directMapBytes >> PageShift));
        }

        Allocator.Initialize(map);
        Cache.Initialize(Allocator);
        Arch::KernelPageTable.Initialize(Allocator);
        Space.Initialize(Cache);
      }

      /**
       * @brief Drains the page cache and counts the free pages.
       * @return The pages free in the allocator.
       */
      Size FreePages() {
        Cache.DrainAll();

        return GetTotalFreePages(Allocator);
      }

      /**
       * @brief Returns the frame a mapped address maps to.
       * @param memory The address.
       * @return Its frame.
       */
      PageFrameNumber FrameOf(const void* memory) const {
        return PageFrameNumber::Containing(
          Arch::KernelPageTable.Translate(VirtualAddress::FromPointer(memory))
            .GetValue()
        );
      }

      /**
       * @brief Checks every layer's bookkeeping.
       */
      void Verify() const {
        Space.Verify();
        Cache.Verify();
        Allocator.Verify();
      }
  };

  /**
   * @brief Returns the direct map pointer of a physical address.
   * @param address The address; inside the fake direct map.
   * @return The bytes at it.
   */
  UInt8* DirectBytes(PhysicalAddress address) {
    return Arch::PhysicalMemory::ToVirtual(address).ToPointer<UInt8>();
  }
}

TEST(KernelAddressSpaceAllocatesWritableMemoryPageByPage) {
  KernelSpaceMachine machine(64 * MiB);
  Size freeBefore = machine.FreePages();
  Size areaBefore = machine.Space.GetFreePageCount();
  auto* memory = static_cast<UInt8*>(
    machine.Space.Allocate(3 * PageSize + 1)
  );

  Expect(memory != nullptr);
  Expect(VirtualAddress::FromPointer(memory).IsAligned(PageSize));
  Expect(GetFakeMappedPageCount() == 4);
  Expect(machine.FreePages() == freeBefore - 4);
  Expect(machine.Space.GetFreePageCount() == areaBefore - 5);

  std::memset(memory, 0x5A, 4 * PageSize);

  // Each page's bytes land in its frame.
  for (Size index = 0; index < 4; ++index) {
    UInt8* page = memory + index * PageSize;
    PageFrameNumber frame = machine.FrameOf(page);

    Expect(DirectBytes(frame.ToAddress())[PageSize - 1] == 0x5A);
  }

  machine.Space.Free(memory);

  Expect(GetFakeMappedPageCount() == 0);
  Expect(machine.FreePages() == freeBefore);
  Expect(machine.Space.GetFreePageCount() == areaBefore);

  machine.Verify();
}

TEST(KernelAddressSpaceLeavesAGuardPageAfterEachRange) {
  KernelSpaceMachine machine(64 * MiB);
  auto* first = static_cast<UInt8*>(machine.Space.Allocate(PageSize));
  auto* second = static_cast<UInt8*>(machine.Space.Allocate(PageSize));
  VirtualAddress guard = VirtualAddress::FromPointer(first + PageSize);

  Expect(second == first + 2 * PageSize);
  Expect(!Arch::KernelPageTable.Translate(guard).HasValue());

  machine.Space.Free(first);
  machine.Space.Free(second);
  machine.Verify();
}

TEST(KernelAddressSpaceAllocatesFromHighMemFirst) {
  KernelSpaceMachine machine(128 * MiB, 64 * MiB);
  void* memory = machine.Space.Allocate(8 * PageSize);

  Expect(memory != nullptr);
  Expect(!(machine.FrameOf(memory) < PageFrameNumber((64 * MiB) >> PageShift)));

  machine.Space.Free(memory);
  machine.Verify();
}

TEST(KernelAddressSpaceFailsCleanly) {
  KernelSpaceMachine machine(64 * MiB);
  Size areaBefore = machine.Space.GetFreePageCount();

  Expect(machine.Space.Allocate(0) == nullptr);
  Expect(machine.Space.Allocate(FakeMappingAreaSize) == nullptr);
  Expect(machine.Space.MapDevice(PhysicalAddress(0x10'0000), 0) == nullptr);
  Expect(machine.Space.GetFreePageCount() == areaBefore);

  machine.Space.Free(nullptr);
  machine.Space.Unmap(nullptr);
  machine.Verify();
}

TEST(KernelAddressSpaceRollsBackWhenFramesRunOut) {
  KernelSpaceMachine machine(64 * MiB);
  Size areaBefore = machine.Space.GetFreePageCount();

  machine.Cache.DrainAll();

  std::vector<Page*> taken = AllocateEverything(machine.Allocator);

  // Leave two frames, then ask for four pages.
  machine.Allocator.FreePages(taken.back(), 0);
  taken.pop_back();
  machine.Allocator.FreePages(taken.back(), 0);
  taken.pop_back();

  Expect(machine.Space.Allocate(4 * PageSize) == nullptr);
  Expect(GetFakeMappedPageCount() == 0);
  Expect(machine.Space.GetFreePageCount() == areaBefore);
  Expect(machine.FreePages() == 2);

  FreeAll(machine.Allocator, taken);
  machine.Verify();
}

TEST(KernelAddressSpaceMapsDevicesAtTheirOffset) {
  KernelSpaceMachine machine(64 * MiB);
  PhysicalAddress registers(0x20'0FF0);
  auto* device = static_cast<volatile UInt8*>(
    machine.Space.MapDevice(registers, 32)
  );

  Expect(device != nullptr);
  Expect(VirtualAddress::FromPointer(device).GetValue() % PageSize == 0xFF0);
  Expect(GetFakeMappedPageCount() == 2);

  device[0] = 0x11;
  device[31] = 0x22;

  Expect(DirectBytes(registers)[0] == 0x11);
  Expect(DirectBytes(registers)[31] == 0x22);

  machine.Space.Unmap(const_cast<UInt8*>(device));

  Expect(GetFakeMappedPageCount() == 0);

  machine.Verify();
}

TEST(KernelAddressSpaceMapsDirectMappedPagesWithoutTheArea) {
  KernelSpaceMachine machine(64 * MiB);
  Page* page = machine.Allocator.AllocatePages(0);
  PhysicalAddress frame = GetFrame(machine.Allocator, page).ToAddress();
  void* memory = machine.Space.MapPage(*page);

  Expect(memory == DirectBytes(frame));
  Expect(GetFakeMappedPageCount() == 0);

  machine.Space.Unmap(memory);
  machine.Allocator.FreePages(page, 0);
  machine.Verify();
}

TEST(KernelAddressSpaceMapsHighMemPagesThroughTheArea) {
  KernelSpaceMachine machine(128 * MiB, 64 * MiB);
  Page* page = machine.Allocator.AllocatePages(0, MemoryZone::HighMem);
  auto* first = static_cast<UInt32*>(machine.Space.MapPage(*page));
  auto* second = static_cast<UInt32*>(machine.Space.MapPage(*page));

  Expect(first != nullptr);
  Expect(second != nullptr);
  Expect(first != second);
  Expect(GetFakeMappedPageCount() == 2);

  first[100] = 0xC0FF'EE00;

  Expect(second[100] == 0xC0FF'EE00);

  machine.Space.Unmap(first);
  machine.Space.Unmap(second);

  Expect(GetFakeMappedPageCount() == 0);

  machine.Allocator.FreePages(page, 0);
  machine.Verify();
}

TEST(KernelAddressSpacePanicsOnTheWrongKindOfRelease) {
  KernelSpaceMachine machine(64 * MiB);
  auto* memory = static_cast<UInt8*>(machine.Space.Allocate(2 * PageSize));
  void* device = machine.Space.MapDevice(PhysicalAddress(0x30'0000), 16);
  Page& allocated = machine.Allocator.GetDatabase().GetPage(
    machine.FrameOf(memory)
  );

  ExpectPanic(machine.Space.Unmap(memory));
  ExpectPanic(machine.Space.Free(device));
  ExpectPanic(machine.Space.Free(memory + PageSize));
  ExpectPanic(static_cast<void>(machine.Space.MapPage(allocated)));

  machine.Space.Free(memory);
  machine.Space.Unmap(device);
  machine.Verify();
}

TEST(KernelAddressSpaceDescribesAddressesOfTheArea) {
  KernelSpaceMachine machine(64 * MiB);
  auto* memory = static_cast<UInt8*>(machine.Space.Allocate(3 * PageSize));
  VirtualAddress start = VirtualAddress::FromPointer(memory);
  AddressDescription mapped =
    machine.Space.DescribeAddress(start + 2 * PageSize + 5);
  AddressDescription guard =
    machine.Space.DescribeAddress(start + 3 * PageSize);
  AddressDescription unused =
    machine.Space.DescribeAddress(start + 4 * PageSize);
  AddressDescription outside =
    machine.Space.DescribeAddress(Arch::KernelPageTable.GetEnd());

  Expect(mapped.Kind == AddressKind::Mapped);
  Expect(mapped.RangeStart == start);
  Expect(mapped.RangePageCount == 3);
  Expect(guard.Kind == AddressKind::GuardPage);
  Expect(guard.RangeStart == start);
  Expect(guard.RangePageCount == 3);
  Expect(unused.Kind == AddressKind::Unused);
  Expect(outside.Kind == AddressKind::Outside);

  machine.Space.Free(memory);

  Expect(
    machine.Space.DescribeAddress(start).Kind == AddressKind::Unused
  );

  machine.Verify();
}

TEST(KernelAddressSpaceDescribesTheGuardPageOfAMappedPage) {
  KernelSpaceMachine machine(128 * MiB, 64 * MiB);
  Page* page = machine.Allocator.AllocatePages(0, MemoryZone::HighMem);
  auto* memory = static_cast<UInt8*>(machine.Space.MapPage(*page));
  AddressDescription guard = machine.Space.DescribeAddress(
    VirtualAddress::FromPointer(memory + PageSize)
  );

  Expect(guard.Kind == AddressKind::GuardPage);
  Expect(guard.RangeStart == VirtualAddress::FromPointer(memory));
  Expect(guard.RangePageCount == 1);

  machine.Space.Unmap(memory);
  machine.Allocator.FreePages(page, 0);
  machine.Verify();
}

TEST(KernelAddressSpaceDescribesEverythingAsOutsideBeforeInitialize) {
  KernelAddressSpace space;
  VirtualAddress start = Arch::KernelPageTable.GetStart();

  Expect(space.DescribeAddress(start).Kind == AddressKind::Outside);
}

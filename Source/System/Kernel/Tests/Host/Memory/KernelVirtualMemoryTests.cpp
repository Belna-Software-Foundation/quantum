/**
 * @file System/Kernel/Tests/Host/Memory/KernelVirtualMemoryTests.cpp
 * @brief Tests for `KernelVirtualMemory`, over the host fakes of the direct
 *        map and `KernelMappings`.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <cstring>
#include <vector>

#include <Arch.hpp>
#include <Memory/KernelVirtualMemory.hpp>
#include <Tests/Framework/Test.hpp>
#include <Tests/Host/Fakes/FakeKernelMappings.hpp>
#include <Tests/Host/Memory/PageAllocatorTesting.hpp>

using namespace Kernel;
using namespace Testing;

namespace {
  /**
   * @brief A fake machine with the page allocator, page cache and kernel
   *        virtual memory set up, as the kernel brings them up.
   */
  struct VirtualMemoryMachine {
      /** @brief The machine's page allocator. */
      PageAllocator Allocator;

      /** @brief The page cache in front of `Allocator`. */
      PageCache Cache;

      /** @brief The kernel virtual memory under test. */
      KernelVirtualMemory Virtual;

      /**
       * @brief Sets up a PC with the given RAM.
       * @param memoryBytes The total RAM of the machine, in bytes.
       * @param directMapBytes Where the direct map ends, in bytes; RAM above
       *        it is HighMem. 0 puts all of RAM in the direct map.
       */
      explicit VirtualMemoryMachine(
        UInt64 memoryBytes,
        UInt64 directMapBytes = 0
      ) {
        BootMemoryMap map = PersonalComputer(memoryBytes);

        if (directMapBytes != 0) {
          SetFakeDirectMapEnd(PageFrameNumber(directMapBytes >> PageShift));
        }

        Allocator.Initialize(map);
        Cache.Initialize(Allocator);
        Arch::KernelMappings::Initialize(Allocator);
        Virtual.Initialize(Cache);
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
          Arch::KernelMappings::Translate(VirtualAddress::FromPointer(memory))
            .GetValue()
        );
      }

      /** @brief Checks every layer's bookkeeping. */
      void Verify() const {
        Virtual.Verify();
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

TEST(KernelVirtualMemoryAllocatesWritableMemoryPageByPage) {
  VirtualMemoryMachine machine(64 * MiB);
  Size freeBefore = machine.FreePages();
  Size areaBefore = machine.Virtual.GetFreeAreaPageCount();
  auto* memory = static_cast<UInt8*>(
    machine.Virtual.Allocate(3 * PageSize + 1)
  );

  Expect(memory != nullptr);
  Expect(VirtualAddress::FromPointer(memory).IsAligned(PageSize));
  Expect(GetFakeMappedPageCount() == 4);
  Expect(machine.FreePages() == freeBefore - 4);
  Expect(machine.Virtual.GetFreeAreaPageCount() == areaBefore - 5);

  std::memset(memory, 0x5A, 4 * PageSize);

  // Each page's bytes land in its frame.
  for (Size index = 0; index < 4; ++index) {
    UInt8* page = memory + index * PageSize;
    PageFrameNumber frame = machine.FrameOf(page);

    Expect(DirectBytes(frame.ToAddress())[PageSize - 1] == 0x5A);
  }

  machine.Virtual.Free(memory);

  Expect(GetFakeMappedPageCount() == 0);
  Expect(machine.FreePages() == freeBefore);
  Expect(machine.Virtual.GetFreeAreaPageCount() == areaBefore);

  machine.Verify();
}

TEST(KernelVirtualMemoryLeavesAGuardPageAfterEachRange) {
  VirtualMemoryMachine machine(64 * MiB);
  auto* first = static_cast<UInt8*>(machine.Virtual.Allocate(PageSize));
  auto* second = static_cast<UInt8*>(machine.Virtual.Allocate(PageSize));
  VirtualAddress guard = VirtualAddress::FromPointer(first + PageSize);

  Expect(second == first + 2 * PageSize);
  Expect(!Arch::KernelMappings::Translate(guard).HasValue());

  machine.Virtual.Free(first);
  machine.Virtual.Free(second);
  machine.Verify();
}

TEST(KernelVirtualMemoryAllocatesFromHighMemFirst) {
  VirtualMemoryMachine machine(128 * MiB, 64 * MiB);
  void* memory = machine.Virtual.Allocate(8 * PageSize);

  Expect(memory != nullptr);
  Expect(!(machine.FrameOf(memory) < PageFrameNumber((64 * MiB) >> PageShift)));

  machine.Virtual.Free(memory);
  machine.Verify();
}

TEST(KernelVirtualMemoryFailsCleanly) {
  VirtualMemoryMachine machine(64 * MiB);
  Size areaBefore = machine.Virtual.GetFreeAreaPageCount();

  Expect(machine.Virtual.Allocate(0) == nullptr);
  Expect(machine.Virtual.Allocate(FakeMappingAreaSize) == nullptr);
  Expect(machine.Virtual.MapDevice(PhysicalAddress(0x10'0000), 0) == nullptr);
  Expect(machine.Virtual.GetFreeAreaPageCount() == areaBefore);

  machine.Virtual.Free(nullptr);
  machine.Virtual.Unmap(nullptr);
  machine.Verify();
}

TEST(KernelVirtualMemoryRollsBackWhenFramesRunOut) {
  VirtualMemoryMachine machine(64 * MiB);
  Size areaBefore = machine.Virtual.GetFreeAreaPageCount();

  machine.Cache.DrainAll();

  std::vector<Page*> taken = AllocateEverything(machine.Allocator);

  // Leave two frames, then ask for four pages.
  machine.Allocator.FreePages(taken.back(), 0);
  taken.pop_back();
  machine.Allocator.FreePages(taken.back(), 0);
  taken.pop_back();

  Expect(machine.Virtual.Allocate(4 * PageSize) == nullptr);
  Expect(GetFakeMappedPageCount() == 0);
  Expect(machine.Virtual.GetFreeAreaPageCount() == areaBefore);
  Expect(machine.FreePages() == 2);

  FreeAll(machine.Allocator, taken);
  machine.Verify();
}

TEST(KernelVirtualMemoryMapsDevicesAtTheirOffset) {
  VirtualMemoryMachine machine(64 * MiB);
  PhysicalAddress registers(0x20'0FF0);
  auto* device = static_cast<volatile UInt8*>(
    machine.Virtual.MapDevice(registers, 32)
  );

  Expect(device != nullptr);
  Expect(VirtualAddress::FromPointer(device).GetValue() % PageSize == 0xFF0);
  Expect(GetFakeMappedPageCount() == 2);

  device[0] = 0x11;
  device[31] = 0x22;

  Expect(DirectBytes(registers)[0] == 0x11);
  Expect(DirectBytes(registers)[31] == 0x22);

  machine.Virtual.Unmap(const_cast<UInt8*>(device));

  Expect(GetFakeMappedPageCount() == 0);

  machine.Verify();
}

TEST(KernelVirtualMemoryMapsDirectMappedPagesWithoutTheArea) {
  VirtualMemoryMachine machine(64 * MiB);
  Page* page = machine.Allocator.AllocatePages(0);
  PhysicalAddress frame = GetFrame(machine.Allocator, page).ToAddress();
  void* memory = machine.Virtual.MapPage(*page);

  Expect(memory == DirectBytes(frame));
  Expect(GetFakeMappedPageCount() == 0);

  machine.Virtual.Unmap(memory);
  machine.Allocator.FreePages(page, 0);
  machine.Verify();
}

TEST(KernelVirtualMemoryMapsHighMemPagesThroughTheArea) {
  VirtualMemoryMachine machine(128 * MiB, 64 * MiB);
  Page* page = machine.Allocator.AllocatePages(0, MemoryZone::HighMem);
  auto* first = static_cast<UInt32*>(machine.Virtual.MapPage(*page));
  auto* second = static_cast<UInt32*>(machine.Virtual.MapPage(*page));

  Expect(first != nullptr);
  Expect(second != nullptr);
  Expect(first != second);
  Expect(GetFakeMappedPageCount() == 2);

  first[100] = 0xC0FF'EE00;

  Expect(second[100] == 0xC0FF'EE00);

  machine.Virtual.Unmap(first);
  machine.Virtual.Unmap(second);

  Expect(GetFakeMappedPageCount() == 0);

  machine.Allocator.FreePages(page, 0);
  machine.Verify();
}

TEST(KernelVirtualMemoryPanicsOnTheWrongKindOfRelease) {
  VirtualMemoryMachine machine(64 * MiB);
  auto* memory = static_cast<UInt8*>(machine.Virtual.Allocate(2 * PageSize));
  void* device = machine.Virtual.MapDevice(PhysicalAddress(0x30'0000), 16);
  Page& allocated = machine.Allocator.GetDatabase().GetPage(
    machine.FrameOf(memory)
  );

  ExpectPanic(machine.Virtual.Unmap(memory));
  ExpectPanic(machine.Virtual.Free(device));
  ExpectPanic(machine.Virtual.Free(memory + PageSize));
  ExpectPanic(static_cast<void>(machine.Virtual.MapPage(allocated)));

  machine.Virtual.Free(memory);
  machine.Virtual.Unmap(device);
  machine.Verify();
}

/**
 * @file System/Kernel/Testing/Host/Memory/PageAllocatorInitializationTests.cpp
 * @brief Implements tests for @ref Kernel::PageAllocator initialization from
 *        awkward boot memory maps.
 * @details Each test hands out every page and checks which frames came back.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <vector>

#include <Arch.hpp>
#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>
#include <Testing/Host/Memory/TestMachines.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Shorthand for the boot memory map's region type.
   */
  using RegionType = BootMemoryMap::RegionType;

  /**
   * @brief Converts a physical byte offset to the frame containing it.
   * @param bytes The physical address, in bytes.
   * @return The page frame number containing the address.
   */
  constexpr PageFrameNumber FrameAt(UInt64 bytes) {
    return PageFrameNumber(bytes >> PageShift);
  }

  /**
   * @brief Collects the frames of every page the allocator will hand out.
   * @details Allocates everything, records each page's frame, then frees all
   *          the pages again.
   * @param allocator The allocator to drain.
   * @return The frames of every page the allocator handed out.
   */
  std::vector<PageFrameNumber> AllFrames(PageAllocator& allocator) {
    std::vector<Page*> pages = AllocateEverything(allocator);
    std::vector<PageFrameNumber> frames;

    for (Page* page : pages) {
      frames.push_back(GetFrame(allocator, page));
    }

    FreeAll(allocator, pages);

    return frames;
  }

  /**
   * @brief Checks that no frame in a list lies in a range.
   * @param frames The frames handed out.
   * @param start The first frame of the range.
   * @param end The frame just past the end of the range.
   * @return `true` if no frame handed out lies in `[start, end)`.
   */
  bool NoneBetween(
    const std::vector<PageFrameNumber>& frames,
    PageFrameNumber start,
    PageFrameNumber end
  ) {
    for (PageFrameNumber frame : frames) {
      if (start <= frame && frame < end) {
        return false;
      }
    }

    return true;
  }

  /**
   * @brief Finds the frames the page frame database itself occupies.
   * @param allocator The allocator whose database to locate.
   * @param start Set to the first frame of the database.
   * @param end Set to the frame just past the end of the database.
   */
  void DatabaseFrames(
    const PageAllocator& allocator,
    PageFrameNumber& start,
    PageFrameNumber& end
  ) {
    const PageFrameDatabase& database = allocator.GetDatabase();
    VirtualAddress first =
      VirtualAddress::FromPointer(&database.GetPage(PageFrameNumber(0)));
    Size bytes = database.GetFrameCount() * sizeof(Page);

    start =
      PageFrameNumber::Containing(Arch::PhysicalMemory::ToPhysical(first));
    end = start + (bytes + PageSize - 1) / PageSize;
  }
}

TEST(InitializationNeverHandsOutTheLowMebibyte) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(16 * MiB));

  std::vector<PageFrameNumber> frames = AllFrames(allocator);

  Expect(!frames.empty());
  Expect(NoneBetween(frames, PageFrameNumber(0), FrameAt(1 * MiB)));

  allocator.Verify();
}

TEST(InitializationNeverHandsOutReservedRegions) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(32 * MiB));

  std::vector<PageFrameNumber> frames = AllFrames(allocator);

  // The kernel image the PC map reserves at 1-2 MiB.
  Expect(NoneBetween(frames, FrameAt(1 * MiB), FrameAt(2 * MiB)));
  Expect(frames.size() == GetTotalManagedPages(allocator));

  allocator.Verify();
}

TEST(InitializationReservesTheDatabaseAboveDmaWhenItCan) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(64 * MiB));

  PageFrameNumber start;
  PageFrameNumber end;

  DatabaseFrames(allocator, start, end);

  Expect(start >= DmaZoneEnd);
  Expect(NoneBetween(AllFrames(allocator), start, end));

  allocator.Verify();
}

TEST(InitializationOnASmallMachine) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(8 * MiB));

  PageFrameNumber start;
  PageFrameNumber end;

  DatabaseFrames(allocator, start, end);

  Expect(start >= FrameAt(2 * MiB));
  Expect(end <= FrameAt(8 * MiB));
  Expect(allocator.GetManagedPageCount(MemoryZone::Normal) == 0);
  Expect(allocator.GetManagedPageCount(MemoryZone::HighMem) == 0);

  // With no Normal zone, Normal requests fall back to Dma.
  Page* page = allocator.AllocatePages(0, MemoryZone::Normal);

  Expect(page != nullptr && page->Zone == MemoryZone::Dma);

  allocator.FreePages(page, 0);

  Expect(NoneBetween(AllFrames(allocator), start, end));

  allocator.Verify();
}

TEST(InitializationSkipsHoles) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  map.Add(1 * MiB, 7 * MiB, RegionType::Usable);
  map.Add(12 * MiB, 20 * MiB, RegionType::Usable);
  allocator.Initialize(map);

  std::vector<PageFrameNumber> frames = AllFrames(allocator);

  Expect(NoneBetween(frames, FrameAt(8 * MiB), FrameAt(12 * MiB)));
  Expect(NoneBetween(frames, FrameAt(32 * MiB), FrameAt(256 * MiB)));
  Expect(frames.size() == GetTotalManagedPages(allocator));

  allocator.Verify();
}

TEST(InitializationLetsReservedWinOverlaps) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  // An unaligned reservation touching two frames inside usable memory.
  map.Add(1 * MiB, 31 * MiB, RegionType::Usable);
  map.Add(4 * MiB + 0x800, 0x1000, RegionType::Reserved);
  allocator.Initialize(map);

  std::vector<PageFrameNumber> frames = AllFrames(allocator);

  Expect(NoneBetween(frames, FrameAt(4 * MiB), FrameAt(4 * MiB) + 2));
  Expect(!NoneBetween(frames, FrameAt(4 * MiB) + 2, FrameAt(4 * MiB) + 3));

  allocator.Verify();
}

TEST(InitializationMergesOverlappingUsableRegions) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  map.Add(1 * MiB, 15 * MiB, RegionType::Usable);
  map.Add(8 * MiB, 16 * MiB, RegionType::Usable);
  map.Add(8 * MiB, 16 * MiB, RegionType::Usable);
  allocator.Initialize(map);

  std::vector<PageFrameNumber> frames = AllFrames(allocator);
  std::vector<bool> seen(FrameAt(24 * MiB).GetValue(), false);

  for (PageFrameNumber frame : frames) {
    Assert(frame < FrameAt(24 * MiB));
    Expect(!seen[frame.GetValue()]);

    seen[frame.GetValue()] = true;
  }

  allocator.Verify();
}

TEST(InitializationTrimsUnalignedUsableRegions) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  map.Add(1 * MiB + 0x123, 3 * MiB, RegionType::Usable);
  allocator.Initialize(map);

  std::vector<PageFrameNumber> frames = AllFrames(allocator);

  // The partial frames at both ends are dropped.
  Expect(NoneBetween(frames, PageFrameNumber(0), FrameAt(1 * MiB) + 1));
  Expect(NoneBetween(frames, FrameAt(4 * MiB), FrameAt(256 * MiB)));

  allocator.Verify();
}

TEST(InitializationSplitsRegionsStraddling16MiB) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  map.Add(12 * MiB, 8 * MiB, RegionType::Usable);
  allocator.Initialize(map);

  Expect(allocator.GetManagedPageCount(MemoryZone::Dma) > 0);
  Expect(allocator.GetManagedPageCount(MemoryZone::Normal) > 0);

  for (PageFrameNumber frame : AllFrames(allocator)) {
    MemoryZone zone = allocator.GetDatabase().GetPage(frame).Zone;

    Expect((frame < DmaZoneEnd) == (zone == MemoryZone::Dma));
  }

  allocator.Verify();
}

TEST(InitializationClipsMemoryTheProcessorCannotAddress) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  // The fake machine addresses 256 MiB. One region runs past that and one
  // lies wholly above 4 GiB; a third has a length that overflows.
  map.Add(1 * MiB, 1024 * MiB, RegionType::Usable);
  map.Add(5 * 1024 * MiB, 1024 * MiB, RegionType::Usable);
  map.Add(200 * MiB, ~UInt64(0), RegionType::Usable);
  allocator.Initialize(map);

  Expect(
    allocator.GetDatabase().GetFrameCount() ==
    FrameAt(FakePhysicalMemorySize).GetValue()
  );
  Expect(GetTotalManagedPages(allocator) > 0);

  allocator.Verify();
}

TEST(InitializationPutsMemoryAboveTheDirectMapInHighMem) {
  PageAllocator allocator;
  BootMemoryMap map = PersonalComputer(256 * MiB);

  SetFakeDirectMapEnd(FrameAt(64 * MiB));
  allocator.Initialize(map);

  PageFrameNumber start;
  PageFrameNumber end;

  DatabaseFrames(allocator, start, end);

  Expect(end <= FrameAt(64 * MiB));
  Expect(
    allocator.GetManagedPageCount(MemoryZone::HighMem) == 192 * MiB / PageSize
  );

  allocator.Verify();
}

TEST(InitializationPanicsWithoutUsableMemory) {
  PageAllocator allocator;
  BootMemoryMap map = EmptyMachine();

  map.Add(0, 1 * MiB, RegionType::Reserved);

  ExpectPanic(allocator.Initialize(map));
}

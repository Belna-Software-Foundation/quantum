/**
 * @file System/Kernel/Testing/Host/Memory/PageAllocatorTests.cpp
 * @brief Implements tests for the @ref Kernel::PageAllocator.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <vector>

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Memory/PageAllocatorTesting.hpp>
#include <Testing/Host/Memory/TestMachines.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

namespace {
  /**
   * @brief Converts a physical byte offset to the frame containing it.
   * @param bytes The physical address, in bytes.
   * @return The page frame number containing the address.
   */
  constexpr PageFrameNumber FrameAt(UInt64 bytes) {
    return PageFrameNumber(bytes >> PageShift);
  }
}

TEST(PageAllocatorAllocatesAndFreesAPage) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(32 * MiB));
  allocator.Verify();

  Size freeBefore = allocator.GetFreePageCount(MemoryZone::Normal);
  Page* page = allocator.AllocatePages(0);

  Assert(page != nullptr);
  Expect(page->IsAllocated());
  Expect(page->ReferenceCount == 1);
  Expect(GetFrame(allocator, page) >= DMAZoneEnd);
  Expect(allocator.GetFreePageCount(MemoryZone::Normal) == freeBefore - 1);

  allocator.Verify();
  allocator.FreePages(page, 0);

  Expect(allocator.GetFreePageCount(MemoryZone::Normal) == freeBefore);

  allocator.Verify();
}

TEST(PageAllocatorSplitsAndMergesBlocks) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(64 * MiB));

  FreeBlockShape before(allocator);
  UInt32 smallest = 0;

  while (before.Counts[1][smallest] == 0) {
    ++smallest;
  }

  Page* page = allocator.AllocatePages(0);

  Assert(page != nullptr);

  // The smallest free block was split in half repeatedly, leaving one free
  // block of each order below it.
  FreeBlockShape after(allocator);

  Expect(after.Counts[1][smallest] == before.Counts[1][smallest] - 1);

  for (UInt32 order = 0; order < smallest; ++order) {
    Expect(after.Counts[1][order] == before.Counts[1][order] + 1);
  }

  allocator.Verify();
  allocator.FreePages(page, 0);

  Expect(FreeBlockShape(allocator) == before);

  allocator.Verify();
}

TEST(PageAllocatorBlocksAreNaturallyAligned) {
  PageAllocator allocator;
  std::vector<Page*> blocks;

  allocator.Initialize(PersonalComputer(64 * MiB));

  for (UInt32 order = 0; order <= PageAllocator::MaximumOrder; ++order) {
    Page* page = allocator.AllocatePages(order);

    Assert(page != nullptr);
    Expect(GetFrame(allocator, page).IsAligned(Size(1) << order));
    Expect(page->Order == order);

    blocks.push_back(page);
  }

  allocator.Verify();

  for (UInt32 order = 0; order <= PageAllocator::MaximumOrder; ++order) {
    allocator.FreePages(blocks[order], order);
  }

  allocator.Verify();
}

TEST(PageAllocatorDMARequestsStayBelow16MiB) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(64 * MiB));

  while (Page* page = allocator.AllocatePages(0, MemoryZone::DMA)) {
    Expect(GetFrame(allocator, page) < DMAZoneEnd);
    Expect(page->Zone == MemoryZone::DMA);
  }

  Expect(allocator.GetFreePageCount(MemoryZone::DMA) == 0);

  allocator.Verify();
}

TEST(PageAllocatorNormalRequestsNeverGetHighMem) {
  PageAllocator allocator;
  BootMemoryMap map = PersonalComputer(128 * MiB);

  SetFakeDirectMapEnd(FrameAt(64 * MiB));
  allocator.Initialize(map);

  Expect(
    allocator.GetManagedPageCount(MemoryZone::HighMem) == 64 * MiB / PageSize
  );

  while (Page* page = allocator.AllocatePages(0, MemoryZone::Normal)) {
    Expect(GetFrame(allocator, page) < FrameAt(64 * MiB));
  }

  Expect(
    allocator.GetFreePageCount(MemoryZone::HighMem) ==
    allocator.GetManagedPageCount(MemoryZone::HighMem)
  );

  allocator.Verify();
}

TEST(PageAllocatorFallsBackToLowerZonesAboveTheirReserve) {
  PageAllocator allocator;
  BootMemoryMap map = PersonalComputer(128 * MiB);

  SetFakeDirectMapEnd(FrameAt(64 * MiB));
  allocator.Initialize(map);

  Size normalReserve = allocator.GetFallbackReserve(MemoryZone::Normal);
  Size dmaReserve = allocator.GetFallbackReserve(MemoryZone::DMA);
  std::vector<Page*> pages;

  Expect(normalReserve > 0);
  Expect(dmaReserve > 0);

  // HighMem requests drain HighMem, then Normal, then DMA: the zone of
  // successive pages only ever steps down.
  while (Page* page = allocator.AllocatePages(0, MemoryZone::HighMem)) {
    if (!pages.empty()) {
      Expect(page->Zone <= pages.back()->Zone);
    }

    pages.push_back(page);
  }

  Expect(allocator.GetFreePageCount(MemoryZone::HighMem) == 0);
  Expect(allocator.GetFreePageCount(MemoryZone::Normal) == normalReserve);
  Expect(allocator.GetFreePageCount(MemoryZone::DMA) == dmaReserve);

  // Requests that name a zone may still use its reserve.
  Page* normal = allocator.AllocatePages(0, MemoryZone::Normal);
  Page* dma = allocator.AllocatePages(0, MemoryZone::DMA);

  Assert(normal != nullptr && dma != nullptr);
  Expect(normal->Zone == MemoryZone::Normal);
  Expect(dma->Zone == MemoryZone::DMA);

  pages.push_back(normal);
  pages.push_back(dma);

  allocator.Verify();
  FreeAll(allocator, pages);
  allocator.Verify();
}

TEST(PageAllocatorReturnsNullWhenExhaustedAndRecovers) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(8 * MiB));

  FreeBlockShape before(allocator);
  std::vector<Page*> pages = AllocateEverything(allocator);

  Expect(pages.size() == GetTotalManagedPages(allocator));
  Expect(GetTotalFreePages(allocator) == 0);
  Expect(allocator.AllocatePages(0, MemoryZone::HighMem) == nullptr);

  allocator.Verify();

  FreeAll(allocator, pages);

  Expect(GetTotalFreePages(allocator) == GetTotalManagedPages(allocator));
  Expect(FreeBlockShape(allocator) == before);

  allocator.Verify();
}

TEST(PageAllocatorPanicsOnDoubleFree) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(32 * MiB));

  Page* page = allocator.AllocatePages(0);

  Assert(page != nullptr);

  allocator.FreePages(page, 0);

  ExpectPanic(allocator.FreePages(page, 0));

  allocator.Verify();
}

TEST(PageAllocatorPanicsOnDoubleFreeOfAMergedPage) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(32 * MiB));

  // Free the upper page of a pair after the lower one, so it merges and is
  // no longer the head of any free block.
  Page* pair = allocator.AllocatePages(1);

  Assert(pair != nullptr);

  allocator.FreePages(pair, 1);

  Page* lower = allocator.AllocatePages(0);
  Page* upper = allocator.AllocatePages(0);

  Assert(lower != nullptr && upper != nullptr);

  allocator.FreePages(lower, 0);
  allocator.FreePages(upper, 0);

  ExpectPanic(allocator.FreePages(upper, 0));

  allocator.Verify();
}

TEST(PageAllocatorPanicsOnMismatchedOrder) {
  PageAllocator allocator;

  allocator.Initialize(PersonalComputer(32 * MiB));

  Page* block = allocator.AllocatePages(2);

  Assert(block != nullptr);
  ExpectPanic(allocator.FreePages(block, 1));
  ExpectPanic(allocator.FreePages(block + 1, 0));
  ExpectPanic(
    static_cast<void>(allocator.AllocatePages(PageAllocator::MaximumOrder + 1))
  );

  allocator.FreePages(block, 2);
  allocator.Verify();
}

TEST(PageAllocatorOrderIsTheSmallestBlockThatFits) {
  Expect(PageAllocator::GetOrder(0) == 0);
  Expect(PageAllocator::GetOrder(1) == 0);
  Expect(PageAllocator::GetOrder(2) == 1);
  Expect(PageAllocator::GetOrder(3) == 2);
  Expect(PageAllocator::GetOrder(1024) == PageAllocator::MaximumOrder);
  Expect(PageAllocator::GetOrder(1025) == PageAllocator::MaximumOrder + 1);
}

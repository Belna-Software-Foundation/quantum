/**
 * @file System/Kernel/Testing/Host/Memory/PageFrameDatabaseTests.cpp
 * @brief Implements tests for @ref Kernel::PageFrameDatabase.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Memory/PageFrameDatabase.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(PageFrameDatabaseConvertsBetweenPagesAndFrames) {
  Page pages[8];
  PageFrameDatabase database;

  database.Initialize(pages, 8);

  Expect(database.GetFrameCount() == 8);
  Expect(database.Contains(PageFrameNumber(7)));
  Expect(!database.Contains(PageFrameNumber(8)));
  Expect(&database.GetPage(PageFrameNumber(5)) == &pages[5]);
  Expect(database.GetFrame(pages[5]) == PageFrameNumber(5));
  Expect(database.GetAddress(pages[5]) == PhysicalAddress(5 * PageSize));
}

TEST(PageFrameDatabaseFindsThePageOfAnAddress) {
  Page pages[8];
  PageFrameDatabase database;

  database.Initialize(pages, 8);

  Expect(database.FindPage(PhysicalAddress(0)) == &pages[0]);
  Expect(database.FindPage(PhysicalAddress(3 * PageSize)) == &pages[3]);
  Expect(database.FindPage(PhysicalAddress(4 * PageSize - 1)) == &pages[3]);
  Expect(database.FindPage(PhysicalAddress(8 * PageSize - 1)) == &pages[7]);
  Expect(database.FindPage(PhysicalAddress(8 * PageSize)) == nullptr);
}

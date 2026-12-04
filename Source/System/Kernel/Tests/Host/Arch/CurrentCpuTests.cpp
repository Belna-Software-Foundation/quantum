/**
 * @file System/Kernel/Tests/Host/Arch/CurrentCpuTests.cpp
 * @brief Tests for the host fake of the current-CPU lookup.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch.hpp>
#include <Tests/Framework/Test.hpp>

using namespace Kernel;

TEST(CurrentCpuIsStableWithinAThread) {
  Expect(&Arch::GetCurrentCpu() == &Arch::GetCurrentCpu());
}

TEST(CurrentCpuDiffersBetweenThreads) {
  UInt32 mainIndex = Arch::GetCurrentCpu().Index;
  UInt32 otherIndex = mainIndex;

  std::thread([&] { otherIndex = Arch::GetCurrentCpu().Index; }).join();

  Expect(otherIndex != mainIndex);
}

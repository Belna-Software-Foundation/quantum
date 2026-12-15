/**
 * @file System/Kernel/Testing/Host/Arch/CurrentCPUTests.cpp
 * @brief Implements tests for the host fake of the current-CPU lookup.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

TEST(CurrentCPUIsStableWithinAThread) {
  Expect(&Arch::GetCurrentCPU() == &Arch::GetCurrentCPU());
}

TEST(CurrentCPUDiffersBetweenThreads) {
  UInt32 mainIndex = Arch::GetCurrentCPU().Index;
  UInt32 otherIndex = mainIndex;

  std::thread([&] { otherIndex = Arch::GetCurrentCPU().Index; }).join();

  Expect(otherIndex != mainIndex);
}

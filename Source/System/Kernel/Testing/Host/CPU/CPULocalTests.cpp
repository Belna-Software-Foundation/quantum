/**
 * @file System/Kernel/Testing/Host/CPU/CPULocalTests.cpp
 * @brief Implements tests for @ref Kernel::CPULocal.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <thread>

#include <Arch.hpp>
#include <Base/Types.hpp>
#include <CPU/CPULocal.hpp>
#include <Testing/Framework/Test.hpp>

using namespace Kernel;

namespace {
  // A per-CPU value in a global object must need no constructor call.
  constinit CPULocal<UInt32> ConstantInitializedCounters {};
}

TEST(CPULocalHasACopyForEveryProcessor) {
  static_assert(CPULocal<UInt32>::Count == MaximumCPUCount);

  CPULocal<UInt32> values {};

  for (UInt32 cpu = 0; cpu < values.Count; ++cpu) {
    values.Get(cpu) = cpu * 10;
  }

  const CPULocal<UInt32>& view = values;

  for (UInt32 cpu = 0; cpu < values.Count; ++cpu) {
    Expect(view.Get(cpu) == cpu * 10);
  }

  Expect(ConstantInitializedCounters.Get(0) == 0);
}

TEST(CPULocalGetCurrentIsTheRunningProcessorsCopy) {
  CPULocal<UInt32> values {};

  Expect(&values.GetCurrent() == &values.Get(Arch::GetCurrentCPU().Index));
  Expect(&values.GetCurrent() == &values.GetCurrent());
}

TEST(CPULocalGivesEachThreadItsOwnCopy) {
  CPULocal<UInt32> values {};
  UInt32* other = nullptr;

  values.GetCurrent() = 1;

  std::thread(
    [&] {
      other = &values.GetCurrent();
      *other = 2;
    }
  ).join();

  Expect(other != &values.GetCurrent());
  Expect(values.GetCurrent() == 1);
  Expect(*other == 2);
}

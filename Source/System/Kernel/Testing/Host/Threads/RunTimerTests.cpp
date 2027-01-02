/**
 * @file System/Kernel/Testing/Host/Threads/RunTimerTests.cpp
 * @brief Implements tests for the @ref Kernel::RunTimer.
 * @author Brandon Belna (bbelna@aol.com)
 * @copyright Copyright 2026 Belna Software Foundation.
 *            Licensed under GNU GPL v2. See LICENSE.md for details.
 */

#include <Testing/Framework/Test.hpp>
#include <Testing/Host/Fakes/FakeCPU.hpp>
#include <Threads/RunTimer.hpp>
#include <Types.hpp>

using namespace Kernel;
using namespace Kernel::Testing;

TEST(RunTimerMeasuresPartsOfATick) {
  // From a slow processor to a fast one.
  for (UInt64 tickLength : {60'000, 1'000'000, 5'000'000}) {
    RunTimer timer;

    AdvanceFakeCycles(12'345);
    timer.Start();
    AdvanceFakeCycles(tickLength);
    timer.HandleTick();

    UInt32 whole = timer.Restart();

    AdvanceFakeCycles(tickLength / 4);

    UInt32 quarter = timer.Restart();

    // Off by at most 2 %, on the slowest processor.
    Expect(whole >= RunTimer::PartsPerTick);
    Expect(whole <= RunTimer::PartsPerTick * 102 / 100);
    Expect(quarter >= RunTimer::PartsPerTick / 4);
    Expect(quarter <= RunTimer::PartsPerTick / 4 * 102 / 100 + 1);
  }
}

TEST(RunTimerLetsNoTimeGoFree) {
  RunTimer timer;

  timer.Start();
  AdvanceFakeCycles(1'000'000);
  timer.HandleTick();

  Expect(timer.Restart() > 0);

  AdvanceFakeCycles(1);

  Expect(timer.Restart() == 1);
}

TEST(RunTimerMeasuresNothingBeforeTheFirstTick) {
  RunTimer timer;

  timer.Start();
  AdvanceFakeCycles(1'000'000);

  Expect(timer.Restart() == 0);
}

TEST(RunTimerRecoversFromTicksAtTheWrongTime) {
  RunTimer timer;

  timer.Start();

  // The first one comes far too late, and then one is skipped for so long that
  // the count does not fit into 32 bits.
  AdvanceFakeCycles(20'000'000);
  timer.HandleTick();

  for (int tick = 0; tick < 200; ++tick) {
    AdvanceFakeCycles(1'000'000);
    timer.HandleTick();
  }

  AdvanceFakeCycles(UInt64(1) << 40);
  timer.HandleTick();

  for (int tick = 0; tick < 200; ++tick) {
    AdvanceFakeCycles(1'000'000);
    timer.HandleTick();
  }

  static_cast<void>(timer.Restart());
  AdvanceFakeCycles(1'000'000);

  UInt32 time = timer.Restart();

  Expect(time >= RunTimer::PartsPerTick * 99 / 100);
  Expect(time <= RunTimer::PartsPerTick * 101 / 100);
}

TEST(RunTimerIsNotFooledByOneLateTick) {
  RunTimer timer;

  timer.Start();

  for (int tick = 0; tick < 50; ++tick) {
    AdvanceFakeCycles(1'000'000);
    timer.HandleTick();
  }

  AdvanceFakeCycles(2'000'000);
  timer.HandleTick();

  static_cast<void>(timer.Restart());
  AdvanceFakeCycles(1'000'000);

  Expect(timer.Restart() >= RunTimer::PartsPerTick * 9 / 10);
}
